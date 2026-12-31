"""FCE3 slot transport and packing for offline LOD preparation."""
import struct
import numpy as np
from car_addons import FCE_HEADER, FCE_TABLES
from new_car_addons import validate_geometry

COLUMNS = (0x3fc, 0x4fc, 0x5fc, 0x6fc)


def slots(blob):
    validate_geometry(blob)
    count, = struct.unpack_from("<I", blob, 0xf8)
    offsets = struct.unpack_from("<6I", blob, 0x10)
    parts = []
    for i in range(count):
        v, nv, t, nt = (struct.unpack_from("<I", blob, col+4*i)[0] for col in COLUMNS)
        tables = []
        for table, (offset, stride) in enumerate(zip(offsets, FCE_TABLES)):
            first, length = (t, nt) if table == 2 else (v, nv)
            start = FCE_HEADER + offset + first*stride
            tables.append(blob[start:start+length*stride])
        parts.append((blob[0xe04+64*i:0xe44+64*i].split(b"\0")[0].decode("ascii"),
                      struct.unpack_from("<3f", blob, 0xfc+12*i), nv, nt, tuple(tables)))
    return parts


def decode(slot):
    _, pivot, nv, nt, tables = slot
    v = np.frombuffer(tables[0], "<f4").reshape(nv, 3)
    normals = np.frombuffer(tables[1], "<f4").reshape(nv, 3)
    words = np.frombuffer(tables[2], "<u4").reshape(nt, 14)
    corners = words[:, 8:].view("<f4").reshape(nt, 2, 3).transpose(0, 2, 1)
    if not all(np.isfinite(x).all() for x in (v, corners, pivot)):
        raise ValueError("Nonfinite geometry")
    failed = ~np.isfinite(normals).all(axis=1)
    if failed.any():
        normals = normals.copy()
        summed = np.zeros_like(normals)
        vertices = words[:, 1:4]
        p = v[vertices]
        np.add.at(summed, vertices, np.cross(p[:, 1]-p[:, 0], p[:, 2]-p[:, 0])[:, None, :])
        lengths = np.linalg.norm(summed, axis=1)
        summed[lengths < 1e-10] = (0., 1., 0.)
        normals[failed] = (summed / np.linalg.norm(summed, axis=1)[:, None])[failed]
    return v, normals, words, corners


def pack_slot(name, pivot, data, damage_tables):
    pos, normals, tri = data
    nv, nt = len(pos), len(tri)
    position_bytes = np.asarray(pos, dtype="<f4").tobytes()
    normal_bytes = np.asarray(normals, dtype="<f4").tobytes()
    if damage_tables:
        extra = position_bytes, normal_bytes
    else:
        extra = bytes(nv * 12), bytes(nv * 12)
    return name, pivot, nv, nt, (position_bytes, normal_bytes, tri.tobytes(), bytes(nv*32), *extra)


def merge(parts, offsets):
    positions, normals, triangles = [], [], []
    count = 0
    for (v, n, t), offset in zip(parts, offsets):
        positions.append(v + np.asarray(offset, dtype=np.float32))
        normals.append(n)
        moved = t.copy()
        moved[:, 1:4] += count
        triangles.append(moved)
        count += len(v)
    return np.concatenate(positions), np.concatenate(normals), np.concatenate(triangles)


def append_slots(blob, original, additions):
    header = bytearray(blob[:FCE_HEADER])
    groups = list(zip(*(part[4] for part in original + additions)))
    tables = [b"".join(group) for group in groups]
    offsets = [sum(map(len, tables[:i])) for i in range(6)]
    vstart = tstart = 0
    for i, (name, pivot, nv, nt, _) in enumerate(original + additions):
        if i >= len(original):
            struct.pack_into("<3f", header, 0xfc + i*12, *pivot)
            encoded = name.encode("ascii")
            header[0xe04 + i*64:0xe44 + i*64] = encoded.ljust(64, b"\0")
        for origin, value in zip(COLUMNS, (vstart, nv, tstart, nt)):
            struct.pack_into("<I", header, origin+4*i, value)
        vstart += nv
        tstart += nt
    struct.pack_into("<2I", header, 4, tstart, vstart)
    struct.pack_into("<6I", header, 0x10, *offsets)
    struct.pack_into("<I", header, 0xf8, len(original + additions))
    output = bytes(header) + b"".join(tables)
    if slots(output)[:len(original)] != original:
        raise ValueError("Existing FCE sections changed")
    if output[0x28:0xf8] != blob[0x28:0xf8] or output[0x7fc:0xe04] != blob[0x7fc:0xe04] or output[0x1804:FCE_HEADER] != blob[0x1804:FCE_HEADER]:
        raise ValueError("Existing metadata changed")
    return output


