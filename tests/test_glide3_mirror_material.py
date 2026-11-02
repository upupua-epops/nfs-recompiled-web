"""Offline numeric/resource tests; no game, browser or proprietary fixtures."""
import base64
from pathlib import Path
import struct
import sys
import unittest
import zlib

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT/'scripts'))
from glide3_mirror_material import analyze, barycentric, coordinates, correlate_frd, fog_factor, png_rgb, refpack, sample, shpi1555


def chunk(kind, payload):
    return struct.pack('>I', len(payload))+kind+payload+struct.pack('>I', zlib.crc32(kind+payload))


def png(width, height, pixels):
    rows = b''.join(b'\0'+bytes(channel for pixel in pixels[y*width:(y+1)*width] for channel in pixel)
                    for y in range(height))
    return b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 2, 0, 0, 0))+chunk(b'IDAT', zlib.compress(rows))+chunk(b'IEND', b'')


def fsh(words, width=2, height=2):
    return struct.pack('<4sII4s4sI', b'SHPI', 40+len(words)*2, 1, b'GIMX', b'TEST', 24)+struct.pack('<IHH8x', 0x7e, width, height)+struct.pack('<%dH'%len(words), *words)


class MirrorMaterialTests(unittest.TestCase):
    def test_refpack_literal_overlap_and_invalid_ranges(self):
        # Four literals, then an overlapping distance-1 copy, terminator.
        packed = b'\x10\xfb\0\0\x07\xe0ABCD\0\0\xfc'
        self.assertEqual(refpack(packed), b'ABCDDDD')
        for data in (packed[:-1], packed+b'\0', b'\x10\xfb\0\0\x03\0\0\xfc', b'BAD'):
            with self.assertRaises(ValueError): refpack(data)

    def test_argb1555_byte_order_alpha_and_rgb_not_premultiplied(self):
        texture, = shpi1555(fsh([0xfc00, 0x83e0, 0x801f, 0x7fff]))
        self.assertEqual(texture['pixels'], [(1, 0, 0, 1), (0, 1, 0, 1), (0, 0, 1, 1), (1, 1, 1, 0)])
        for data in (fsh([0xffff]*3), fsh([0xffff]*4)[:-1]):
            with self.assertRaises(ValueError): shpi1555(data)

    def test_perspective_uv_and_affine_color_are_separate(self):
        vertices = [[0, 0, .2, 1, 1, 0, 0, 1, 0, 0],
                    [4, 0, .2, 2, 0, 1, 0, 1, 512, 0],
                    [0, 4, .2, 4, 0, 0, 1, 1, 0, 1024]]
        weights = barycentric(vertices, 1, 1)
        self.assertEqual(weights, (.5, .25, .25))
        q, uv, color = coordinates(vertices, weights)
        self.assertEqual(q, 2)
        self.assertEqual(uv, [.25, .5])  # Affine UV would be (.25,.25).
        self.assertEqual(color, [.5, .25, .25, 1])
        with self.assertRaises(ValueError): barycentric([vertices[0]]*3, 0, 0)
        for v in vertices: v[3] = -1
        with self.assertRaises(ValueError): coordinates(vertices, weights)

    def test_linear_repeat_uses_texel_centers_and_unbounded_original_uv(self):
        texture, = shpi1555(fsh([0xfc00, 0x83e0, 0x801f, 0xffff]))
        self.assertEqual(sample(texture, [.25, .25]), [1, 0, 0, 1])
        self.assertEqual(sample(texture, [1.25, 3.25]), [1, 0, 0, 1])
        self.assertEqual(sample(texture, [0, 0]), [.5, .5, .5, 1])
        self.assertEqual(sample(texture, [-.25, -.25]), [1, 1, 1, 1])

    def test_complete_fog_table_and_fractional_position(self):
        table = list(range(64))
        self.assertEqual(fog_factor(1, table), 0)
        self.assertAlmostEqual(fog_factor(.625, table), 3/255)
        self.assertAlmostEqual(fog_factor(.6875, table), 2.5/255)
        self.assertEqual(fog_factor(0, table), 63/255)
        with self.assertRaises(ValueError): fog_factor(1, [0, 255])

    def test_png_crc_and_rgb_round_trip(self):
        data = png(2, 1, [(10, 20, 30), (250, 240, 230)])
        self.assertEqual(png_rgb(data), (2, 1, [(10, 20, 30), (250, 240, 230)]))
        with self.assertRaises(ValueError): png_rgb(data[:-1])
        bad = bytearray(data); bad[-2] ^= 1
        with self.assertRaises(ValueError): png_rgb(bad)

    def test_all_five_png_filters_reconstruct_rgb(self):
        previous = [9, 23, 41, 57, 73, 89]; current = [17, 37, 59, 83, 109, 139]
        for mode in range(5):
            encoded = []
            for i, channel in enumerate(current):
                a, b, c = current[i-3] if i >= 3 else 0, previous[i], previous[i-3] if i >= 3 else 0
                p = a+b-c
                paeth = min(((abs(p-a), 0, a), (abs(p-b), 1, b), (abs(p-c), 2, c)))[2]
                encoded.append((channel-(0, a, b, (a+b)//2, paeth)[mode]) & 255)
            data = b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR', struct.pack('>IIBBBBB', 2, 2, 8, 2, 0, 0, 0))+chunk(b'IDAT', zlib.compress(bytes([0]+previous+[mode]+encoded)))+chunk(b'IEND', b'')
            self.assertEqual(png_rgb(data)[2], [(9, 23, 41), (57, 73, 89), (17, 37, 59), (83, 109, 139)])

    def test_area_comparison_keeps_a_deliberate_outlier(self):
        vertices = [[0, 0, .2, 1, 1, 1, 1, 1, 0, 0], [4, 0, .2, 1, 1, 1, 1, 1, 256, 0],
                    [4, 4, .2, 1, 1, 1, 1, 1, 256, 256], [0, 4, .2, 1, 1, 1, 1, 1, 0, 256]]
        event = dict(kind='draw', source=100, native='test', nativeCall=1,
                     uniforms=dict(combine=[1, 1], fogEnabled=False, fogColor=[0, 0, 0]),
                     texture=dict(parameters=dict(min=9729, mag=9729, wrapS=10497, wrapT=10497, baseLevel=0, maxLevel=0)))
        events = [dict(event, vertices=vertices[:3], samples={'0':dict(sourceRGBA8=[255]*4)}),
                  dict(event, vertices=[vertices[i] for i in (0, 2, 3)], samples={'1':dict(sourceRGBA8=[255]*4)})]
        pixels = [(255, 255, 255)]*16
        capture = dict(complete=True, target='mirror', width=4, height=4, events=events,
                       selection=dict(points=[dict(x=2, y=0), dict(x=0, y=2)]),
                       images=dict(frame=dict(png='data:image/png;base64,'+base64.b64encode(png(4, 4, pixels)).decode())))
        resource = fsh([0xffff]*4)
        result = analyze(capture, resource, [0]*64)
        self.assertEqual(result['region']['pixels'], 12)  # Four diagonal-edge centers excluded.
        self.assertEqual(result['region']['withinOne'], 12)
        pixels[2] = (0, 0, 0)
        capture['images']['frame']['png'] = 'data:image/png;base64,'+base64.b64encode(png(4, 4, pixels)).decode()
        result = analyze(capture, resource, [0]*64)
        self.assertEqual(result['region']['pixels'], 12)
        self.assertEqual(result['region']['withinOne'], 11)
        self.assertEqual(result['region']['maxChannelError'], 255)

    def test_original_material_uv_color_correspondence_when_locally_available(self):
        # Local-only integration check; no resource bytes are copied into Git.
        root = ROOT/'local/resource-audit-egqtxajs/original-cd-files/GAMEDATA/TRACKS/TRK000'
        if not (root/'TR000.QFS').exists() or not (root/'TR00.FRD').exists():
            self.skipTest('Optional original Hometown resources unavailable')
        textures = shpi1555(refpack((root/'TR000.QFS').read_bytes()))
        texture, = [t for t in textures if t['name'] == '0130']
        self.assertEqual((texture['width'], texture['height']), (64, 64))
        self.assertTrue(all(pixel[3] == 1 for pixel in texture['pixels']))
        # Actual uncut corner attributes from the captured native fan.
        vertices = [[364.888671875, 45.79343032836914, .1762567162513733, .11871644109487534,
                     .4470588266849518, .4000000059604645, .48627451062202454, 1, 30.15397834777832, 120.61591339111328],
                    [270.3584289550781, 46.017269134521484, .1758659929037094, .12067007273435593,
                     1, 1, .8274509906768799, 1, .24134014546871185, 122.60079193115234]]
        correlation = correlate_frd(root/'TR00.FRD', texture['index'], [dict(vertices=vertices)])
        candidate, = correlation['endpointCandidates']
        self.assertEqual((candidate['block'], candidate['group'], candidate['descriptor']), (0, 0, 34))
        self.assertEqual(candidate['indices'], (165, 129, 128, 166))
        self.assertEqual([point['vertex'] for point in candidate['endpoints']], [128, 166])


if __name__ == '__main__':
    unittest.main()
