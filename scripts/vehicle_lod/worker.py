"""Background Blender entry point for the offline vehicle LOD worker."""
import argparse
import json
import struct
import sys
from pathlib import Path

import numpy as np

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parent)]
from car_addons import parse_viv, write_viv
from fixed_view import draw, png
from automatic_vehicle_lods import has_native_levels, extra_slots, is_tiny
from mesh import append_slots, decode, merge, pack_slot, slots
import retopology as mesh


class Atlas(mesh.Atlas):
    def __init__(self, raw, protected):
        self.header = raw[:18]
        width, height = struct.unpack_from("<HH", raw, 12)
        if width != height or width not in (256, 512) or raw[0] or raw[17] & 0x30:
            raise ValueError("unsupported source atlas")
        self.edge = width
        self.original = np.frombuffer(raw, np.uint8, width*height*4, 18).reshape(height, width, 4)[::-1]
        self.footer = raw[18+width*height*4:]
        self.pixels = self.original.copy()
        self.before = mesh.used_pixels(protected, width)
        self.occupied = self.before.copy()
        self.patches = []

    def sample(self, uv):
        xy = np.clip(np.floor(np.asarray(uv)*self.edge).astype(int), 0, self.edge-1)
        return self.original[xy[..., 1], xy[..., 0]].astype(float)


def roof_lights(part, blob, police):
    pos, normals, words, _ = decode(part)
    if not police:
        return np.zeros(len(words), dtype=bool), None
    tris = pos[words[:, 1:4]] + part[1]
    count, = struct.unpack_from("<I", blob, 52)
    if not 1 <= count <= 16:
        raise ValueError("police marker count outside supported range")
    xyz = np.array([struct.unpack_from("<3f", blob, 56+12*j) for j in range(count)])
    roof = xyz[(xyz[:, 1] > tris[:, :, 1].max()-.30) & (np.abs(xyz[:, 2]) < 1.25)]
    if not len(roof):
        raise ValueError("roof light markers could not be identified")
    midpoint = tris.mean(axis=1)
    mask = (midpoint[:, 1] > roof[:, 1].max()-.085) & (
        np.linalg.norm(midpoint[:, None, [0, 2]]-roof[None, :, [0, 2]], axis=2).min(axis=1) < .32)
    if not 3 <= mask.sum() <= 160:
        raise ValueError(f"roof marker neighborhood contains {mask.sum()} faces")
    rows = words[mask].copy()
    ids, remap = np.unique(rows[:, 1:4], return_inverse=True)
    rows[:, 1:4] = remap.reshape(-1, 3)
    return mask, (pos[ids], normals[ids], rows)


def body(part, limit, excluded):
    try:
        return mesh.body_geometry(part, limit, excluded)[:2]
    except ValueError:
        positions, _, records, _ = decode(part)
        pos, faces, indices = mesh.clean_mesh(positions, records[:, 1:4])
        faces = faces[~excluded[indices]]
        visible = mesh.visible_components(pos, faces, mesh.components(faces, len(pos)))
        selected = np.concatenate([faces[group] for group, _ in visible])
        return mesh.decimate(pos, selected, limit)


def wheel(part, segments, atlas, patch):
    if patch is not None:
        origin, span = (value * (256. / atlas.edge) for value in patch)
        return mesh.transfer_wheel(part, segments, atlas, (origin, span))
    points, faces = mesh.wheel_geometry(part, segments)
    return mesh.transfer_body(part, points, faces, atlas, {})


def grouped(parts):
    names = [p[0].strip().upper().replace(";", ":") for p in parts]
    if has_native_levels(names):
        return [parts[:5], parts[5:10], parts[10:11], parts[11:12]]
    if len(parts) >= 5:
        tiny = [part for part, name in zip(parts[5:], names[5:]) if is_tiny(name)]
        return [parts[:5], [], [], tiny[:1]]
    raise ValueError(f"unsupported layout with {len(parts)} slots")


def wheel_axis(slot):
    v, _, _, _ = decode(slot)
    lo, hi = v.min(axis=0), v.max(axis=0)
    span = hi-lo
    if (span[0]>=.85*min(span[1:]) or max(span[1:])>=1.28*min(span[1:])
            or np.max(np.abs(lo+hi)[1:])*.5 > .085):
        raise ValueError("wheel does not have a supported centred X axis")


def fields(archive, member, policy, police, picture):
    nominal = tuple(min(a,b) for a,b in zip(policy["budgets"], (1200,600,34)))
    methods = ("collapse", "components", "reconstruction", "trim")
    attempts = [(method, nominal) for method in methods]
    # Tightening the target may destroy disconnected panels or paint
    # mapping. Budget limits are per vehicle and include wheels.
    ceiling = tuple(policy["budgets"])
    if ceiling != nominal:
        for factor in (1.10, 1.20, 1.35, 2.0):
            relaxed = tuple(min(c, round(n*factor)) for n,c in zip(nominal[:2],ceiling[:2])) + (ceiling[2],)
            for method in ("collapse", "components"):
                if (method, relaxed) not in attempts:
                    attempts.append((method, relaxed))
            if relaxed == ceiling:
                break
    failures = []
    for method, budget in attempts:
        trial = dict(archive)
        try:
            result = fields_for_method(trial, member, budget, police, picture, method)
        except (ValueError, RuntimeError) as exc:
            failures.append({"method":method,"budgets":budget,"reason":str(exc)})
            continue
        archive.update(trial)
        return {**result, "method":method, "budgets":budget, "attempts":failures}
    raise ValueError(f"{member}: all LOD attempts rejected: {json.dumps(failures)}")


def fields_for_method(archive, member, budgets, police, picture, method):
    key, source = archive[member]
    parts = slots(source)
    old = grouped(parts)
    high = old[0]
    extras = extra_slots(source)
    if 12+len(extras) > 64 or (not old[1] and any(not parts[index][0].upper().startswith(":O") for index in extras)):
        raise ValueError("unknown supplemental FCE layout")
    supplements = [parts[index] for index in extras]
    for item in high[1:]:
        wheel_axis(item)
    protected = [part for source_key in ("car.fce", "carm.fce", "cop.fce") if source_key in archive
                 for part in slots(archive[source_key][1])]
    atlas = Atlas(archive["car00.tga"][1], protected)
    safe_atlas = all(np.max(np.abs(decode(part)[3]), initial=0.) <= 1.1 for part in protected)
    patches = []
    for item in high[1:]:
        if not safe_atlas:
            patches.append(None)
            continue
        try:
            patches.append(mesh.make_wheel_texture(item, atlas))
        except ValueError:
            patches.append(None)
    excluded, lights = roof_lights(high[0], source, police)
    damage = any(any(part[4][4]) for part in high)
    counts = [sum(part[3] for part in group) for group in old]
    selected = [high]
    corrected = []
    for level, (cap, segments, ratio) in enumerate(zip(budgets, (12, 8, 6), (.80, .69, .55)), 1):
        previous = sum(part[3] for part in selected[-1])
        keep = 0 < counts[level] <= cap and counts[level] < previous
        if keep and level == 2:
            overlap, colour = inspect_views(high, old[level], atlas, small=True)
            keep = min(overlap) >= .78 and max(colour) <= 40
        if keep:
            selected.append(old[level])
            corrected.append(False)
            continue
        corrected.append(True)
        target = min(cap, int(previous*ratio))
        if level == 3:
            # The far dispatch has a single rigid part. Use the validated
            # Low mesh as a source if a ~30-face proxy drops the silhouette.
            base = selected[-1][0]
            v, _, faces, _ = decode(base)
            points, faces, _ = mesh.clean_mesh(v, faces[:, 1:4])
            final = None
            for limit in sorted({target, min(previous-1, 64), min(previous-1, 120), min(previous-1, 200), min(previous-1, 330)}):
                try:
                    points2, faces2 = mesh.decimate(points, faces, limit, 0.)
                    tiny = mesh.transfer_body(base, points2, faces2, atlas, {})
                    block = pack_slot(":TB", base[1], mesh.compact_mesh(tiny), damage)
                    overlap, colour = inspect_views(high, [block], atlas, small=True)
                    if min(overlap) >= .73 and max(colour) <= 40:
                        final = block
                        break
                except (RuntimeError, ValueError):
                    continue
            if final is None:
                # A far alias keeps EA's 12-slot dispatch and preserves
                # the accepted geometry when a usable proxy is unavailable.
                final = (":TB", *base[1:])
            selected.append([final])
            continue
        wheel_budget = 4*(segments-1)
        wheels = []
        for item, patch in zip(high[1:], patches):
            if item[3] <= wheel_budget:
                data = decode(item)[:3]
            elif method == "trim":
                pos, _, words, _ = decode(item)
                pos, faces, _ = mesh.clean_mesh(pos, words[:,1:4])
                pos, faces = mesh.simplify_component(pos, faces, wheel_budget, False)
                data = mesh.transfer_body(item, pos, faces, atlas, {})
            else:
                data = wheel(item, segments, atlas, patch)
            wheels.append(data)
        available = target-sum(len(data[2]) for data in wheels)-(0 if lights is None else len(lights[2]))
        if available < 4:
            raise ValueError("wheel and light geometry leaves no room for the body")
        if method == "collapse":
            v, f = body(high[0], available, excluded)
        else:
            v, f = mesh.component_body(high[0], available, excluded, method == "reconstruction")
        charts = {}
        if method == "trim" and safe_atlas:
            occupied = atlas.occupied.copy()
            mark = len(atlas.patches)
            try:
                charts = mesh.side_projections(high[0], atlas)
            except ValueError:
                # A rejected atlas allocation must not consume texture space.
                atlas.pixels[~occupied] = atlas.original[~occupied]
                atlas.occupied = occupied
                del atlas.patches[mark:]
        outer = mesh.transfer_body(high[0], v, f, atlas, charts)
        if lights is not None:
            outer = merge([outer, lights], [(0, 0, 0), (0, 0, 0)])
        pieces = [outer, *wheels]
        if level == 1:
            names = [item[0].replace(":H", ":M", 1) if item[0].startswith(":H")
                     else default for item, default in zip(high, (":MB", ":MLFW", ":MRFW", ":MLRW", ":MRRW"))]
            selected.append([(name, *item[1:]) if index and item[3] <= wheel_budget
                             else pack_slot(name, item[1], mesh.compact_mesh(data), damage)
                             for index, (name, item, data) in enumerate(zip(names, high, pieces))])
        else:
            pivot = np.array(high[0][1])
            combined = merge(pieces, [np.array(item[1])-pivot for item in high])
            selected.append([pack_slot(":LB", pivot, mesh.compact_mesh(combined), damage)])
    lower = sum(selected[1:], []) + supplements
    model = bytearray(append_slots(source, high, lower))
    # Preserve padding in legacy optional-slot names and their exact pivots.
    for staged, original in enumerate(extras, 12):
        for origin, width in ((0xe04, 64), (0xfc, 12)):
            start, end = origin+width*staged, origin+width*original
            model[start:start+width] = source[end:end+width]
    model = bytes(model)
    stats = visuals(selected, atlas, picture, supplements)
    after = [sum(part[3] for part in group) for group in selected]
    if not after[0] > after[1] > after[2] >= after[3] > 0:
        raise ValueError(f"no effective reduction: {after}")
    if not all(not changed or stat["silhouette"] >= gate and stat["colourError"] <= 40
               for stat, gate, changed in zip(stats, (.84, .78, .73), corrected)):
        raise ValueError(f"fixed camera quality gate failed: {stats}")
    archive[member] = key, model
    archive["car00.tga"] = archive["car00.tga"][0], atlas.bytes()
    return {"before":counts, "after":after, "visual":stats,
            "farAlias":after[2] == after[3],
            "farBudgetException":after[3] > budgets[2]}


CAMERAS = ((3, 1.5, 5), (-3, 1.5, -5), (5, .7, 0), (-5, .7, 0))
def raster(parts, pixels, camera, small):
    return draw(parts, pixels[::-1, :, :][:, :, [2, 1, 0, 3]], camera,
                172, 46 if small else 78, 12 if small else 25)


def compare(base, test):
    a, high = base
    b, low = test
    overlap = high & low
    iou = float(np.count_nonzero(overlap)/max(1, np.count_nonzero(high | low)))
    error = float(np.abs(a[overlap].astype(float)-b[overlap]).mean()) if overlap.any() else 255.
    return iou, error


def inspect_views(high, candidate, atlas, small):
    pairs = [compare(raster(high, atlas.original, cam, small),
                     raster(candidate, atlas.pixels, cam, small)) for cam in CAMERAS]
    return [x[0] for x in pairs], [x[1] for x in pairs]


def visuals(levels, atlas, picture, extra):
    score = [[], [], []]
    panels = []
    for cam in CAMERAS:
        for small in (False, True):
            base = raster(levels[0]+extra, atlas.original, cam, small)
            others = [raster(group+extra, atlas.pixels, cam, small) for group in levels[1:]]
            panels.append(np.concatenate([base[0], *(item[0] for item in others)], axis=1))
            for i, item in enumerate(others):
                if small or i < 2:
                    score[i].append(compare(base, item))
    png(picture, np.concatenate(panels, axis=0))
    return [{"silhouette":round(min(x[0] for x in group), 4),
             "colourError":round(max(x[1] for x in group), 2)} for group in score]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("request", type=Path)
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    request = json.loads(args.request.read_text())
    for task in request:
        work = Path(task["work"])
        try:
            archive = parse_viv((work/"source.viv").read_bytes(), task["id"])
            result = {}
            for member in task["members"]:
                result[member] = fields(archive, member, task["policy"], task["police"],
                                        work/(member+".png"))
            (work/"candidate.viv").write_bytes(write_viv(archive))
            record = {"members":result}
        except (ValueError, RuntimeError, TypeError, UnicodeError, struct.error) as error:
            record = {"reason":str(error)}
        (work/"result.json").write_text(json.dumps(record))
        print(task["id"], record, flush=True)


if __name__ == "__main__":
    main()
