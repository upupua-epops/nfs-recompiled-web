"""Offline planning, private cache and validation for imported vehicle LODs."""
from hashlib import file_digest, sha256
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import tempfile
from time import monotonic

from car_addons import FCE_HEADER, FCE_TABLES, parse_viv
from new_car_addons import validate_geometry
from reviewed_vehicle_lods import ATLAS_MARGIN

WORKER = Path(__file__).with_name("vehicle_lod")
SHA256_PATTERN = re.compile(r"[0-9a-f]{64}")
DEFAULT_BUDGETS = (1200, 600, 34)
DEFAULT_LIMITS = (1440, 780, 34)
PART_RANGES = (0x3fc, 0x4fc, 0x5fc, 0x6fc)
MEMBERS = ("car.fce", "carm.fce")
META = ((0x28, 0xf8), (0x7fc, 0xe04), (0x1804, FCE_HEADER))


def write_private(path, data):
    with tempfile.NamedTemporaryFile(dir=path.parent, delete=False) as file:
        temporary = Path(file.name)
        file.write(data)
    try:
        os.replace(temporary, path)
    finally:
        temporary.unlink(missing_ok=True)


def ranges(blob):
    count, = struct.unpack_from("<I", blob, 0xf8)
    return [tuple(struct.unpack_from("<I", blob, start+4*i)[0] for start in PART_RANGES)
            for i in range(count)]


def slot_names(blob):
    return [blob[0xe04+64*i:0xe44+64*i].split(b"\0")[0].decode("ascii").strip().upper()
            for i in range(len(ranges(blob)))]


def has_native_levels(names):
    names = [name.strip().replace(";", ":") for name in names]
    if (len(names) < 12 or names[10] not in (":LB", ":SB", "SMALL BODY", "LOW BODY")
            or names[11] not in (":TB", "TINY BODY")):
        return False
    # Some FCE editors preserve the High labels when they copy its five
    # parts into the native Medium block. Low and Tiny still mark its end.
    if names[:5] == names[5:10]:
        return True
    medium_wheels = names[6:10]
    return ((names[5].startswith("MEDIUM ") or names[5] == ":MB")
            and len(set(medium_wheels)) == 4
            and all(name.startswith((":M", "MEDIUM ")) for name in medium_wheels))


def counts(blob):
    parts = [part[3] for part in ranges(blob)]
    names = slot_names(blob)
    if has_native_levels(names):
        return [sum(parts[:5]), sum(parts[5:10]), parts[10], parts[11]]
    if len(parts) >= 5:
        return [sum(parts[:5]), 0, 0, next((faces for name, faces in zip(names[5:], parts[5:])
                                           if is_tiny(name)), 0)]
    return []


def is_tiny(name):
    return name.strip().replace(";", ":") in (":TB", "TINY BODY")


def extra_slots(blob):
    names = slot_names(blob)
    if has_native_levels(names):
        return list(range(12, len(names)))
    return [i for i in range(5, len(names)) if not is_tiny(names[i])]


def functional_levels(blob):
    levels = counts(blob)
    return bool(levels and levels[0] > levels[1] > levels[2] > 0
                and all(part[3] > 0 for part in ranges(blob)[5:11]))


def incomplete_members(archive):
    names = [name for name in MEMBERS if name in archive]
    if "car.fce" not in names:
        return ["car.fce"]
    return [name for name in names if not functional_levels(archive[name][1])]


def report_unprepared(items):
    for key, payload in items.items():
        missing = incomplete_members(parse_viv(payload, key))
        if missing:
            print(f"Vehicle LOD {key}: PENDING_CORRECTION ({', '.join(missing)}) — "
                  f"automatic generation was not enabled", flush=True)


def needs_lod(blob, budgets):
    levels = counts(blob)
    if not levels:
        return True
    _, medium, low, far = levels
    return not (functional_levels(blob) and low >= far > 0 and medium <= budgets[0] and low <= budgets[1])


def part_bytes(data, part):
    first_vertex, vertices, first_face, faces = ranges(data)[part]
    offset = struct.unpack_from("<6I", data, 0x10)
    sections = []
    for i, (start, stride) in enumerate(zip(offset, FCE_TABLES)):
        first, count = (first_face, faces) if i == 2 else (first_vertex, vertices)
        begin = FCE_HEADER+start+first*stride
        sections.append(data[begin:begin+count*stride])
    return (data[0xfc+12*part:0x108+12*part], data[0xe04+64*part:0xe44+64*part], *sections)


def verify_geometry(before, after, budgets):
    validate_geometry(after)
    old, final = counts(before), counts(after)
    extras = extra_slots(before)
    if len(ranges(after)) != 12 + len(extras) or not old or not final:
        raise ValueError("invalid native LOD layout")
    if any(before[a:b] != after[a:b] for a, b in META):
        raise ValueError("dimensions, dummies or colours changed")
    for original, staged in zip([*range(5), *extras], [*range(5), *range(12, 12+len(extras))]):
        if part_bytes(before, original) != part_bytes(after, staged):
            raise ValueError(f"original slot {original} changed")
    if final[0] != old[0] or not functional_levels(after) or not final[2] >= final[3] > 0:
        raise ValueError("invalid reduction sequence")
    if final[1] > budgets[0] or final[2] > budgets[1]:
        raise ValueError("generated LOD exceeded budget")


def verify_archive(before, candidate, members, budgets, label):
    source, review = parse_viv(before, label), parse_viv(candidate, label)
    if source.keys() != review.keys():
        raise ValueError("archive members changed")
    for name, member in source.items():
        if name in members:
            if review[name][0] != member[0]:
                raise ValueError("FCE name changed")
            verify_geometry(member[1], review[name][1], budgets)
        elif name != "car00.tga" and member != review[name]:
            raise ValueError("a non-LOD archive member changed")
    # The worker allocates only unused atlas texels. A second, independent
    # check protects every original UV rectangle, including alternate meshes.
    original, updated = source["car00.tga"][1], review["car00.tga"][1]
    if original != updated:
        verify_pixels(original, updated, source)


def verify_pixels(original, updated, source):
    edge, = struct.unpack_from("<H", original, 12)
    end = 18+4*edge*edge
    if len(original) != len(updated) or original[:18] != updated[:18] or original[end:] != updated[end:]:
        raise ValueError("atlas format changed")
    changed = [i for i in range(edge*edge) if original[18+4*i:22+4*i] != updated[18+4*i:22+4*i]]
    occupied = [0]*edge
    from math import ceil, floor, isfinite
    for name in (*MEMBERS, "cop.fce"):
        if name not in source:
            continue
        model = source[name][1]
        for part in range(len(ranges(model))):
            triangles = part_bytes(model, part)[4]
            for i in range(0, len(triangles), 56):
                uv = struct.unpack_from("<6f", triangles, i+32)
                if not all(isfinite(v) and abs(v) <= 1.1 for v in uv):
                    raise ValueError("unsupported UV range for atlas updates")
                x0 = max(0, floor(min(uv[:3])*edge)-ATLAS_MARGIN-1)
                x1 = min(edge, ceil(max(uv[:3])*edge)+ATLAS_MARGIN+1)
                y0 = max(0, floor(min(uv[3:])*edge)-ATLAS_MARGIN-1)
                y1 = min(edge, ceil(max(uv[3:])*edge)+ATLAS_MARGIN+1)
                if x1 > x0:
                    mask = ((1 << (x1-x0))-1) << x0
                    for y in range(y0, y1):
                        occupied[y] |= mask
    for i in changed:
        y, x = divmod(i, edge)
        if occupied[edge-1-y] & (1 << x):
            raise ValueError("atlas update overlaps original geometry")


def policies(cache):
    path = cache/"exceptions.json"
    if not path.exists():
        return {}
    result = json.loads(path.read_text())
    if not isinstance(result, dict):
        raise ValueError("LOD exceptions must be an object keyed by ID")
    for key, record in result.items():
        if (not re.fullmatch(r"[a-z0-9]{4}|traffic/(?:pursuit/)?[0-9]{4}", key)
                or not isinstance(record, dict) or not str(record.get("reason", "")).strip()
                or set(record) - {"reason", "keep", "budgets"}
                or "keep" in record and not isinstance(record["keep"], bool)
                or "budgets" in record and (not isinstance(record["budgets"], list)
                    or len(record["budgets"]) != 3 or not all(type(x) is int for x in record["budgets"])
                    or not 3000 >= record["budgets"][0] > record["budgets"][1] > record["budgets"][2] >= 12)):
            raise ValueError(f"invalid private LOD exception for {key}")
    return result


def blender_path():
    explicit = os.environ.get("NFS_LOD_BLENDER")
    if explicit:
        return shutil.which(explicit)
    mac = Path("/Applications/Blender.app/Contents/MacOS/Blender")
    return shutil.which("blender") or (str(mac) if mac.is_file() else None)


# Compatibility with the phase-2 cache, whose key included the Blender binary.
# Only these two dependencies changed when the LOD mode was introduced.
LEGACY_SOURCE_HASHES = {
    "automatic_vehicle_lods.py": "d0c2738d5068d1487b304a113b9e4a2bf31d968f2c87a14982681cc7df26e8c8",
    "car_addons.py": "f94fce7ae0b35bf668168f39a927123a1c7b345fd34975f06eece2e319f782e8",
}


def cache_fingerprints(cache, blender):
    files = sorted([*WORKER.glob("*.py"), Path(__file__), Path(__file__).with_name("reviewed_vehicle_lods.py"),
                    Path(__file__).with_name("new_car_addons.py"), Path(__file__).with_name("car_addons.py")])
    fingerprints = [(path.name, sha256(path.read_bytes()).hexdigest()) for path in files]
    current = sha256(b"vehicle-lod-v2" + b"".join(bytes.fromhex(digest) for _, digest in fingerprints))
    # Retain the binary digest so an already identified legacy cache can be
    # opened later without the executable. Blender is never launched here.
    digest_file = cache/"legacy-blender.sha256"
    tool = digest_file.read_text().strip() if digest_file.is_file() else ""
    if not SHA256_PATTERN.fullmatch(tool) and blender:
        with open(blender, "rb") as stream:
            tool = file_digest(stream, "sha256").hexdigest()
        write_private(digest_file, (tool+"\n").encode("ascii"))
    legacy = ""
    if SHA256_PATTERN.fullmatch(tool):
        prefix = b"".join(bytes.fromhex(LEGACY_SOURCE_HASHES.get(name, digest)) for name, digest in fingerprints)
        legacy = sha256(prefix + bytes.fromhex(tool)).hexdigest()
    return current.hexdigest(), legacy


def load_candidate(entries, source, targets, budgets, label, key):
    record, bundle = entries/(key+".json"), entries/(key+".viv")
    if (not record.is_file() or record.is_symlink() or not bundle.is_file() or bundle.is_symlink()
            or bundle.stat().st_size > 64*1024*1024):
        return None
    try:
        result = json.loads(record.read_text())
        candidate = bundle.read_bytes()
        if "members" in result and sha256(candidate).hexdigest() == result["sha256"]:
            verify_archive(source, candidate, targets, budgets, label)
            return candidate, result
    except (OSError, ValueError, TypeError, KeyError, struct.error):
        pass
    return None


def prepare_lods(items, cache, mode="auto"):
    """Return staged VIVs and per-car decisions. Ordered input is processed in one worker."""
    if mode not in ("auto", "on", "off"):
        raise ValueError(f"invalid vehicle LOD mode {mode!r}")
    start = monotonic()
    cache.mkdir(mode=0o700, parents=True, exist_ok=True)
    entries = cache/"cache"
    entries.mkdir(mode=0o700, exist_ok=True)
    exceptions = policies(cache)
    original = {key: data for key, (data, _) in items.items()}
    output = dict(original)
    decisions = {}
    blender = blender_path()
    fingerprints = cache_fingerprints(cache, blender)
    with tempfile.TemporaryDirectory(prefix="prepare-", dir=cache) as temp:
        workdir = Path(temp)
        pending = []
        for key, (source, police) in items.items():
            exception = exceptions.get(key, {})
            budgets = exception.get("budgets", DEFAULT_BUDGETS)
            try:
                viv = parse_viv(source, key)
                missing = incomplete_members(viv)
                if "car.fce" not in viv:
                    raise ValueError("missing car.fce")
                targets = [name for name in MEMBERS if name in viv and needs_lod(viv[name][1], budgets)]
            except (ValueError, struct.error) as error:
                decisions[key] = {"status":"pending", "reason":str(error)}
                continue
            if exception.get("keep") and not missing:
                decisions[key] = {"status":"exception", "reason":exception["reason"]}
                continue
            if not targets:
                decisions[key] = {"status":"kept", **({"reason":exception["reason"]} if exception else {})}
                continue
            budgets = exception.get("budgets", DEFAULT_LIMITS)
            policy = {"budgets":budgets, "exception":exception}
            source_hash = sha256(source).hexdigest()
            keys = [sha256(json.dumps([fingerprint, source_hash, police, policy],
                                      sort_keys=True).encode()).hexdigest()
                    for fingerprint in fingerprints if fingerprint]
            cache_key = keys[0]
            for key_candidate in keys:
                cached = load_candidate(entries, source, targets, budgets, key, key_candidate)
                if cached is None:
                    continue
                candidate, result = cached
                if key_candidate != cache_key:
                    write_private(entries/(cache_key+".viv"), candidate)
                    write_private(entries/(cache_key+".json"), json.dumps(result, sort_keys=True).encode())
                output[key] = candidate
                decisions[key] = {**result, "status":"cached", "cacheKey":cache_key}
                break
            if key in decisions:
                continue
            if mode == "off" or not blender:
                reason = "Blender generation disabled by --lod=off" if mode == "off" else (
                    "Blender is required for a cache miss. Install Blender or set NFS_LOD_BLENDER.")
                decisions[key] = {"status":"pending", "reason":reason, "membersPending":targets}
                continue
            work = workdir/f"vehicle-{len(pending)}"
            work.mkdir()
            (work/"source.viv").write_bytes(source)
            pending.append({"work":str(work), "id":key, "members":targets, "policy":policy,
                            "police":police, "cacheKey":cache_key})
        if pending:
            request = workdir/"request.json"
            request.write_text(json.dumps(pending))
            try:
                process = subprocess.run([blender, "-b", "--factory-startup", "-t", "1",
                                          "--python-exit-code", "1", "--python", str(WORKER/"worker.py"),
                                          "--", str(request)], check=False)
                worker_status = f"exit {process.returncode}"
            except OSError as error:
                worker_status = f"could not start Blender: {error}"
            for task in pending:
                key, work, cache_key = task["id"], Path(task["work"]), task["cacheKey"]
                try:
                    result = json.loads((work/"result.json").read_text())
                    if "members" in result:
                        data = (work/"candidate.viv").read_bytes()
                        verify_archive(original[key], data, task["members"], task["policy"]["budgets"], key)
                        result["sha256"] = sha256(data).hexdigest()
                        write_private(entries/(cache_key+".viv"), data)
                        write_private(entries/(cache_key+".json"), json.dumps(result, sort_keys=True).encode())
                        output[key] = data
                except (OSError, ValueError, TypeError, KeyError, struct.error) as error:
                    result = {"reason":f"worker/validation failure ({worker_status}): {error}"}
                for member in task["members"]:
                    picture = work/(member+".png")
                    if picture.is_file():
                        write_private(entries/(cache_key+"-"+member+".png"), picture.read_bytes())
                decisions[key] = {**result, "status":"generated" if "members" in result else "pending",
                                  "cacheKey":cache_key}
                if "members" not in result:
                    decisions[key]["membersPending"] = task["members"]
    print(f"Vehicle LOD: {len(decisions)} resources in {monotonic()-start:.2f} s", flush=True)
    for key, result in decisions.items():
        if result["status"] == "pending":
            pending_members = ", ".join(result.get("membersPending", MEMBERS))
            print(f"Vehicle LOD {key}: PENDING_CORRECTION ({pending_members}) {result['reason']}", flush=True)
        elif result["status"] != "kept":
            print(f"Vehicle LOD {key}: {result['status']} {result.get('reason', '')}", flush=True)
    write_private(cache/"last-import.json", json.dumps(decisions, indent=2, sort_keys=True).encode())
    failed = [key for key, result in decisions.items() if result["status"] == "pending"]
    if mode == "on" and failed:
        details = "; ".join(f"{key}: {decisions[key]['reason']}" for key in failed)
        raise ValueError(f"--lod=on could not prepare valid vehicle LODs: {details}")
    return output, decisions

