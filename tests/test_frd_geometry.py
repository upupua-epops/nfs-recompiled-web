import hashlib
from pathlib import Path
import struct
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'scripts'))
from frd_geometry import Reader, polygons, read_frd, point_triangle_distance


def fixture():
    data = bytearray(28) + struct.pack('<I', 0)
    data += struct.pack('<15f', *([0.] * 15))  # Position and bounds.
    data += struct.pack('<6I', 4,4,4,4,4,0)
    data += struct.pack('<12f', 0,0,0, 1,0,0, 1,0,1, 0,0,1)
    data += bytes(16) + b'\xff\xff' * 600 + bytes(32)
    data += struct.pack('<II6H2B',1,1,0,1,2,3,0,0,0,0)
    data += bytes(6*4 + 4*4 + 5*4)  # Other terrain, objects, extra chunks.
    data += struct.pack('<I',1) + bytes(47)
    return data


class FrdGeometry(unittest.TestCase):
    def test_surface_distance_interior_edge_and_degenerate(self):
        a,b,c=(0,0,0),(2,0,0),(0,2,0)
        self.assertEqual(point_triangle_distance((.5,.5,3),a,b,c),3)
        self.assertEqual(point_triangle_distance((1,1,0),a,b,c),0)
        self.assertAlmostEqual(point_triangle_distance((2,2,0),a,b,c),2**.5)
        self.assertEqual(point_triangle_distance((1,3,0),a,b,a),3)
        self.assertEqual(point_triangle_distance((0,0,4),a,a,a),4)

    def parse(self, data):
        with tempfile.TemporaryDirectory(prefix='frd-geometry-') as directory:
            path=Path(directory)/'synthetic.frd'
            path.write_bytes(data)
            return read_frd(path)

    def test_counts_indices_and_exact_end(self):
        data=fixture();result=self.parse(data)
        self.assertEqual(result['blocks'][0]['terrain'][0][0]['indices'],(0,1,2,3))
        self.assertEqual(result['bytes'],len(data))
        for invalid in (data[:-1],data+b'\0'):
            with self.assertRaises(ValueError):self.parse(invalid)

    def test_invalid_counts_indices_and_nonfinite_vertices_fail(self):
        data=fixture()
        for offset,fmt,value in [(28,'I',0xffffffff),(32+68,'I',5),(32+84,'f',float('nan'))]:
            invalid=data.copy();struct.pack_into('<'+fmt,invalid,offset,value)
            with self.assertRaises(ValueError):self.parse(invalid)
        with self.assertRaisesRegex(ValueError,'Invalid vertex index'):
            polygons(Reader(struct.pack('<6H2B',0,1,2,4,0,0,0,0)),1,4)

    def test_hometown_original_and_specific_lod_contacts(self):
        path=ROOT/'local/web-data-modern/gamedata/tracks/trk000/tr00.frd'
        original=ROOT/'local/resource-audit-egqtxajs/original-cd-files/GAMEDATA/TRACKS/TRK000/TR00.FRD'
        if not path.exists() or not original.exists():self.skipTest('Local game resources unavailable')
        self.assertEqual(path.read_bytes(),original.read_bytes())
        self.assertEqual(hashlib.sha256(path.read_bytes()).hexdigest(),'53cdf71f6c8016c2cf3691d9f55d93892cbb43a7209659fde388d54a418ed6bf')
        geometry=read_frd(path);self.assertEqual(len(geometry['blocks']),120)
        self.assertEqual(geometry['textureCount'],559)
        for block_id in (83,87):
            block=geometry['blocks'][block_id]
            self.assertEqual(len(block['objects'][0][0]['polygons']),25)
            # These fixed object vertices precede all three terrain partitions.
            self.assertLess(max(i for p in block['objects'][0][0]['polygons'] for i in p['indices']),block['partitions'][2])
        b=geometry['blocks'][83]
        self.assertEqual(b['vertices'][0],b['vertices'][150])
        self.assertEqual(b['vertices'][33],b['vertices'][146])
        for lod in range(3):
            edges={tuple(sorted((a,c))) for group in b['terrain'][2*lod:2*lod+2] for p in group
                   for a,c in zip(p['indices'],p['indices'][1:]+p['indices'][:1])}
            self.assertTrue({(146,148),(148,150)}.issubset(edges))
        b=geometry['blocks'][87]
        self.assertEqual(b['vertices'][0],b['vertices'][199])
        self.assertEqual(b['vertices'][33],b['vertices'][197])
        for lod in range(3):
            used={i for group in b['terrain'][2*lod:2*lod+2] for p in group for i in p['indices']}
            if lod==2:self.assertTrue({197,198,199}.issubset(used))
            else:self.assertTrue({197,198,199}.isdisjoint(used))
        # Resource-level facts only: no claim of a missing pixel, selected LOD or screenshot identity.


if __name__ == '__main__':unittest.main()
