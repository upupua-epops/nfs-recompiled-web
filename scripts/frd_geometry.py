"""Read-only NFS III FRD geometry inspection; never invokes the game or renderer.

Layout checked against Modern sub_419c20 and the original local FRD. External
format reference: AndyGura/nfs-resources-converter resources/NFS3.md (FrdMap).
Independent implementation; unknown records fail explicitly instead of guessing.
"""
import math
import struct
from pathlib import Path


def point_triangle_distance(point, a, b, c):
    """Euclidean surface distance; no winding, visibility or runtime assumption."""
    def minus(u, v): return tuple(x-y for x,y in zip(u,v))
    def dot(u, v): return sum(x*y for x,y in zip(u,v))
    ab, ac, ap = minus(b,a), minus(c,a), minus(point,a)
    aa, bb, cc = dot(ab,ab), dot(ab,ac), dot(ac,ac)
    denominator = aa*cc - bb*bb
    if denominator > 0:
        v = (cc*dot(ap,ab)-bb*dot(ap,ac))/denominator
        w = (aa*dot(ap,ac)-bb*dot(ap,ab))/denominator
        if v >= 0 and w >= 0 and v+w <= 1:
            projected = tuple(a[i]+v*ab[i]+w*ac[i] for i in range(3))
            return math.dist(point,projected)
    distances = []
    for u,v in ((a,b),(b,c),(c,a)):
        edge, delta = minus(v,u), minus(point,u)
        size = dot(edge,edge)
        t = max(0.,min(1.,dot(delta,edge)/size)) if size else 0.
        distances.append(math.dist(point,tuple(u[i]+t*edge[i] for i in range(3))))
    return min(distances)


class Reader:
    def __init__(self, data):
        self.data = data
        self.pos = 0

    def take(self, size):
        if size < 0 or self.pos + size > len(self.data):
            raise ValueError(f'Truncated FRD at 0x{self.pos:x}, need {size}')
        start = self.pos
        self.pos += size
        return self.data[start:self.pos]

    def unpack(self, fmt):
        return struct.unpack('<' + fmt, self.take(struct.calcsize('<' + fmt)))

    def count(self, minimum=1):
        value, = self.unpack('I')
        if value > (len(self.data) - self.pos) // minimum:
            raise ValueError(f'Impossible FRD count {value} at 0x{self.pos-4:x}')
        return value


def polygons(reader, count, vertices):
    result = []
    for _ in range(count):
        offset = reader.pos
        row = reader.unpack('6H2B')
        if any(index >= vertices for index in row[:4]):
            raise ValueError(f'Invalid vertex index at 0x{offset:x}: {row[:4]} / {vertices}')
        result.append(dict(offset=offset, indices=row[:4], texture=row[4], textureFlags=row[5], flags=row[6], extra=row[7]))
    return result


def points(reader, count):
    values = [reader.unpack('3f') for _ in range(count)]
    if any(not math.isfinite(x) for value in values for x in value):
        raise ValueError('Nonfinite FRD vertex')
    return values


def read_frd(path):
    reader = Reader(Path(path).read_bytes())
    reader.take(28)
    last = reader.count(1316)
    blocks = []
    for index in range(last + 1):
        start = reader.pos
        position = reader.unpack('3f')
        bounds = points(reader, 4)
        counts = reader.unpack('6I')
        vertex_count, high, low, medium, duplicate, obj = counts
        if vertex_count != duplicate or not obj <= low <= medium <= high <= vertex_count:
            raise ValueError(f'Invalid vertex partitions in block {index}: {counts}')
        vertices = points(reader, vertex_count)
        reader.take(4 * vertex_count)
        neighbours = [reader.unpack('2H') for _ in range(300)]
        metadata = reader.unpack('8I')
        _, positions, polys, vroad, xobj, polyobj, sounds, lights = metadata
        reader.take(positions * 8 + polys * 8 + vroad * 12 + xobj * 20)
        object_refs = reader.take(polyobj * 20)
        reader.take((sounds + lights) * 16)
        blocks.append(dict(index=index, offset=start, end=reader.pos, position=position,
                           bounds=bounds, vertices=vertices, partitions=counts,
                           neighbours=neighbours, metadata=metadata, objectRefs=object_refs,
                           terrain=[], objects=[], objectCounts=[]))
    for block in blocks:
        count = len(block['vertices'])
        for group in range(7):
            size = reader.count(14)
            items = []
            if size:
                repeated = reader.count(14)
                if repeated != size:
                    raise ValueError('FRD terrain count prefix mismatch')
                items = polygons(reader, size, count)
            block['terrain'].append(items)
        for group in range(4):
            size = reader.count(1)
            objects = []
            if size:
                for _ in range(reader.count(4)):
                    kind, = reader.unpack('I')
                    if kind == 1:
                        items = polygons(reader, reader.count(14), count)
                    elif kind in (3, 4):
                        items = []
                    else:
                        raise ValueError(f'Unsupported FRD polygon object kind {kind}')
                    objects.append(dict(kind=kind, polygons=items))
            if sum(len(obj['polygons']) for obj in objects) != size:
                raise ValueError('FRD polygon object count mismatch')
            block['objects'].append(objects)
            block['objectCounts'].append(size)
    polygon_end = reader.pos
    extras = []
    for group in range(4 * len(blocks) + 1):
        objects = []
        for _ in range(reader.count(36)):
            start = reader.pos
            kind, cross, unknown = reader.unpack('3I')
            if kind == 4:
                origin = reader.unpack('3f')
                reader.take(4)
                frames = []
            elif kind == 3:
                reader.take(20)
                num_frames, delay = reader.unpack('2H')
                frames = [reader.unpack('3i4h') for _ in range(num_frames)]
                origin = tuple(x / 65536 for x in frames[0][:3]) if frames else None
            else:
                raise ValueError(f'Unsupported extra object kind {kind} at {start:x}')
            vertices = points(reader, reader.count(16))
            reader.take(4 * len(vertices))
            polys = polygons(reader, reader.count(14), len(vertices))
            objects.append(dict(offset=start, kind=kind, cross=cross, origin=origin,
                                frames=frames, vertices=vertices, polygons=polys))
        extras.append(objects)
    texture_start = reader.pos
    texture_count = reader.count(47)
    reader.take(texture_count * 47)
    if reader.pos != len(reader.data):
        raise ValueError(f'Unconsumed FRD bytes: {len(reader.data)-reader.pos} at {reader.pos:x}')
    all_polygons = [p for b in blocks for group in b['terrain'] for p in group]
    all_polygons += [p for b in blocks for group in b['objects'] for obj in group for p in obj['polygons']]
    all_polygons += [p for group in extras for obj in group for p in obj['polygons']]
    if any(p['texture'] >= texture_count for p in all_polygons):
        raise ValueError('Invalid FRD texture reference')
    return dict(blocks=blocks, extras=extras, polygonEnd=polygon_end,
                textureStart=texture_start, textureCount=texture_count, bytes=len(reader.data))
