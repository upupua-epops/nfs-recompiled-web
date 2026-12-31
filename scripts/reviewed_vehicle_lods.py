"""Optional import of explicitly reviewed Medium and Low FCE3 geometry."""
from hashlib import sha256
import json
import math
import os
from pathlib import Path
import re
import struct
import warnings

from car_addons import fce_parts, parse_viv, validate_texture

SLOTS = (":HB", ":HLFW", ":HRFW", ":HLRW", ":HRRW")
SHA256 = re.compile(r"[0-9a-f]{64}")
ATLAS_MARGIN = 4


def load_lod_review(cache=None):
    """A local review file is the opt-in. A build never runs Blender."""
    path = os.environ.get("NFS_VEHICLE_LOD_REVIEW")
    if not path:
        default = cache / "reviewed" / "review.json" if cache else None
        if default is None or not default.is_file():
            return None
        path = default
    path = Path(path).resolve(strict=True)
    document = json.loads(path.read_text())
    if (not isinstance(document, dict) or document.get("schema") != 1
            or not isinstance(document.get("approved"), dict)):
        raise ValueError("invalid vehicle LOD review manifest")
    return path.parent, document["approved"]


def slot_name(model, slot):
    return model[0xe04+64*slot:0xe44+64*slot].split(b"\0", 1)[0].decode("ascii")


def pivot(model, slot):
    start = 0xfc + 12*slot
    return model[start:start+12]


def original_atlas_regions(parts, edge):
    for _, _, tables in parts:
        for offset in range(0, len(tables[2]), 56):
            coords = struct.unpack_from("<6f", tables[2], offset+32)
            if not all(math.isfinite(x) for x in coords):
                raise ValueError("invalid original atlas geometry")
            for x in coords:
                if abs(x) > 1.1:
                    raise ValueError("unsupported wrapped atlas coordinates")
            left = max(0, math.floor(edge*min(coords[:3]))-ATLAS_MARGIN-1)
            right = min(edge, math.ceil(edge*max(coords[:3]))+ATLAS_MARGIN+1)
            bottom = max(0, math.floor(edge*min(coords[3:]))-ATLAS_MARGIN-1)
            top = min(edge, math.ceil(edge*max(coords[3:]))+ATLAS_MARGIN+1)
            yield left, right, bottom, top


def validate_atlas(before, after, original):
    if before == after:
        return
    validate_texture(after, "car00.tga", (256, 512))
    edge, = struct.unpack_from("<H", before, 12)
    end = 18 + 4*edge*edge
    if before[:18] != after[:18] or before[end:] != after[end:] or len(before) != len(after) or before[17]&0x30:
        raise ValueError("reviewed atlas changed the original layout")
    protected = [bytearray(edge) for _ in range(edge)]
    for y in range(edge):
        if y < ATLAS_MARGIN or y >= edge-ATLAS_MARGIN:
            protected[y][:] = b"\1"*edge
        else:
            protected[y][:ATLAS_MARGIN] = protected[y][-ATLAS_MARGIN:] = b"\1"*ATLAS_MARGIN
    for name in ("car.fce", "carm.fce", "cop.fce"):
        if name not in original:
            continue
        model = original[name][1]
        count, = struct.unpack_from("<I", model, 0xf8)
        for x0,x1,y0,y1 in original_atlas_regions(fce_parts(model,(count,)), edge):
            if x1 > x0:
                for y in range(y0,y1):
                    protected[y][x0:x1] = b"\1"*(x1-x0)
    for y, row in enumerate(protected):
        for x, used in enumerate(row):
            if used:
                start = 18 + ((edge-1-y)*edge+x)*4
                if before[start:start+4]!=after[start:start+4]:
                    raise ValueError("reviewed atlas would change a texel used by existing geometry")


def verify_lod_archive(source, candidate, label):
    original = parse_viv(source,label)
    reviewed = parse_viv(candidate,label)
    if original.keys()!=reviewed.keys() or any(
            original[k]!=reviewed[k] for k in original if k not in ("car.fce","car00.tga")):
        raise ValueError("reviewed archive changed audio, performance, identity or another original member")
    before, after = original["car.fce"][1], reviewed["car.fce"][1]
    old, new = fce_parts(before,(5,)), fce_parts(after,(12,))
    high = [slot_name(before,i) for i in range(5)]
    medium = [name.replace(":H",":M",1) for name in high]
    if (set(high)!=set(SLOTS) or high[0]!=":HB" or new[:5]!=old or
            [slot_name(after,i) for i in range(12)] != high+medium+[":LB",":TB"]):
        raise ValueError("reviewed archive changed original slots or added an unknown layout")
    # EA routes 11 or fewer parts through the legacy renderer. Its 12-part
    # layout requires a far slot, so reuse Low intact for the last dispatch.
    if new[11] != new[10] or pivot(after,11) != pivot(after,10):
        raise ValueError("reviewed archive has an invalid far slot")
    if any(pivot(after,i)!=pivot(before,i%5) for i in range(11)):
        raise ValueError("reviewed archive displaced an original pivot")
    if any(before[a:b]!=after[a:b] for a,b in ((0x28,0xf8),(0x7fc,0xe04),(0x1804,0x1f04))):
        raise ValueError("reviewed archive changed dimensions, dummies or palette")
    high_count = sum(n for _,n,_ in old)
    med_count = sum(n for _,n,_ in new[5:10])
    if not (0 < new[10][1] <= 660 and new[10][1] < med_count <= 1320 and med_count < high_count):
        raise ValueError("reviewed archive exceeds the LOD budgets")
    if any(n<=0 for _,n,_ in new[5:]):
        raise ValueError("reviewed archive contains an empty LOD part")
    for _, _, tables in new[5:]:
        for table in (tables[0], tables[1]):
            if any(not all(math.isfinite(x) for x in row) for row in struct.iter_unpack("<3f", table)):
                raise ValueError("reviewed archive contains invalid generated geometry")
    validate_atlas(original["car00.tga"][1],reviewed["car00.tga"][1],original)
    return high_count, med_count, new[10][1]


def reviewed_lod(source, car_id, review):
    if not review:
        return source
    directory, entries = review
    entry = entries.get(car_id)
    if entry is None:
        return source
    try:
        if sha256(source).hexdigest()!=entry.get("sourceSha256"):
            raise ValueError("source bytes differ from the reviewed input")
        digest = entry.get("candidateSha256", "")
        key = entry.get("cacheKey", "")
        if not SHA256.fullmatch(digest) or not SHA256.fullmatch(key):
            raise ValueError("invalid reviewed cache identity")
        path = directory/"cache"/(key+".viv")
        if path.is_symlink() or not path.is_file() or path.stat().st_size>64*1024*1024:
            raise ValueError("reviewed cache entry is missing or invalid")
        data = path.read_bytes()
        if sha256(data).hexdigest()!=digest:
            raise ValueError("cached asset checksum differs from accepted review")
        counts = verify_lod_archive(source,data,car_id)
    except (AttributeError, KeyError, OSError, TypeError, ValueError, struct.error) as error:
        warnings.warn(f"{car_id}: keeping original geometry ({error})", stacklevel=2)
        return source
    print(f"Reviewed LOD {car_id}: High {counts[0]}, Medium {counts[1]}, Low {counts[2]}", flush=True)
    return data
