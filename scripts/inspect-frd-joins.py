#!/usr/bin/env python3
"""Inspect original FRD topology/LOD contacts without launching a game or browser."""
import argparse
import hashlib
import json
import math
from pathlib import Path
from frd_geometry import read_frd, point_triangle_distance


def inspect(path):
    geometry = read_frd(path)
    blocks = geometry['blocks']
    all_polys = [p for b in blocks for group in b['terrain'] for p in group]
    all_polys += [p for b in blocks for group in b['objects'] for obj in group for p in obj['polygons']]
    terrain_vertices = []
    for lod in range(3):
        terrain_vertices.append([(b['index'], index, b['vertices'][index]) for b in blocks
                                 for index in sorted({i for group in b['terrain'][2*lod:2*lod+2]
                                                      for p in group for i in p['indices']})])
    candidates = []
    # Resource candidates, NOT an assertion that a screenshot belongs to one.
    for block_id, group_id, object_id in [(51,2,2),(51,2,5),(52,2,4),(52,2,7),(83,0,0),(87,0,0)]:
        b = blocks[block_id]
        obj = b['objects'][group_id][object_id]
        ids = sorted({i for p in obj['polygons'] for i in p['indices']})
        contacts = []
        # Two original bridge meshes have inspectable end-contact vertices.
        for i in ([0,1,32,33,34,35] if block_id in (83,87) else []):
            point = b['vertices'][i]
            nearest = []
            for lod in range(3):
                distance, owner, index, vertex = min((math.dist(point,p),owner,index,p)
                                                     for owner,index,p in terrain_vertices[lod])
                near = dict(lod=lod, distance=distance, block=owner, vertex=index, point=vertex)
                if i in (0,33):
                    # Check interiors too: a missing duplicate vertex does not imply a hole.
                    surfaces = [tuple(bb['vertices'][j] for j in p['indices'])
                                for bb in blocks[max(0,block_id-1):block_id+2]
                                for group in bb['terrain'][2*lod:2*lod+2] for p in group]
                    near['nearbyTerrainSurfaceDistanceBothDiagonals'] = [
                        min(point_triangle_distance(point,quad[a],quad[b],quad[c])
                            for quad in surfaces for a,b,c in split)
                        for split in (((0,1,2),(0,2,3)),((0,1,3),(1,2,3)))]
                nearest.append(near)
            contacts.append(dict(bridgeVertex=i, point=point, nearestTerrainVertices=nearest))
        candidates.append(dict(block=block_id, group=group_id, object=object_id,
                               position=b['position'], vertexPartitions=b['partitions'],
                               terrainCounts=[len(g) for g in b['terrain']],
                               quads=[dict(localPolygon=n, **p) for n,p in enumerate(obj['polygons'])],
                               objectVertexIds=ids, contacts=contacts))
    return dict(sha256=hashlib.sha256(Path(path).read_bytes()).hexdigest(), bytes=geometry['bytes'],
                blocks=len(blocks), extraChunks=len(geometry['extras']), textures=geometry['textureCount'],
                maxBlockVertexIndex=max(i for p in all_polys for i in p['indices']),
                blockPolygons=len(all_polys), candidateBridges=candidates,
                limits='Exact point contact is not triangle coverage or runtime submission. Candidate identity in the screenshots is unconfirmed. No game/renderer/browser executed.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('frd', type=Path)
    parser.add_argument('--original', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    output = args.output.resolve()
    if output.exists() or not any(output.is_relative_to(root/name) for name in ('local','build')):
        parser.error('Choose a new output under local/ or build/')
    if args.frd.read_bytes() != args.original.read_bytes():
        raise ValueError('Staged FRD differs from original reference; investigate before inferring original topology')
    result = inspect(args.frd)
    result['originalReferenceIdentical'] = True
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(result, indent=2) + '\n')
    print(f"FRD-JOINS-PASS: {result['blocks']} blocks, {result['blockPolygons']} block quads, all indices/counts checked; original equals staged. No runtime identity or visual fix claimed.")


if __name__ == '__main__':
    main()
