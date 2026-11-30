"""Tests for independently addressable optional cars. No EA assets."""

from contextlib import redirect_stdout
from hashlib import sha256
import io
import json
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest

from test_car_addons import apply_addons, fedata, model, performance, read_viv, texture, viv
from new_car_addons import CAPACITY, GUID_PREFIX, canonical_texture


def fixture(base, count, inactive=()):
    inputs, game = base / 'addons', base / 'game'
    originals = game / 'gamedata/carmodel/orig'
    originals.mkdir(parents=True)
    (originals / 'car.viv').write_bytes(b'stock car')
    (game / 'nfs3.ini').write_bytes(b'AllowHugeTextures=0\nOwnHeapLimitMb=32\n')
    for i in range(1, count):
        if i in inactive:
            continue
        car_id = f'x{i:03}'
        package = inputs / car_id
        package.mkdir(parents=True)
        doc = {'id': car_id, 'schema': 1, 'type': 'new-car', 'serial': 50 + i,
               'reward': f'win:{i % 8}:{(i >> 3) & 1}:{(i >> 4) & 1}:{(i >> 5) & 1}'}
        if i >= 64:
            doc['reward'] = f'ea:{1 << (i - 64)}'
        (package / 'addon.json').write_text(json.dumps(doc))
        metadata = bytearray(fedata(b'q', b'Original-name collision', b'Red'))
        struct.pack_into('<4H', metadata, 10, 1, 3, 0, 0)
        viv(package / 'CAR.VIV', **{'car.fce': model(1.0), 'car00.tga': texture(256),
                                  'fedata.eng': bytes(metadata), 'carp.txt': performance(1, 1, 1400)})
    return inputs, game


class NewCars(unittest.TestCase):
    def prepared(self, count, inactive=()):
        directory = TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        inputs, game = fixture(Path(directory.name), count, inactive)
        with redirect_stdout(io.StringIO()):
            apply_addons(inputs, game)
        return inputs, game

    def test_limits_and_shared_manifest(self):
        for count in (49, 50, 51, 65):
            with self.subTest(count=count):
                inputs, game = self.prepared(count)
                manifest = json.loads((game / 'vehicle-addons.json').read_text())
                self.assertEqual(len(manifest['newCars']) + 1, count)
                self.assertIn('car-catalogue.tsv', manifest['files'])
                stable = {name: sha256((game / name).read_bytes()).hexdigest()
                          for name in manifest['files']}
                encoded = json.dumps(stable, sort_keys=True, separators=(',', ':')).encode()
                self.assertEqual(manifest['sha256'], sha256(encoded).hexdigest())
                self.assertEqual((game / 'gamedata/carmodel/orig/car.viv').read_bytes(), b'stock car')
                last = f'x{count - 1:03}'
                members = read_viv(game / f'gamedata/carmodel/{last}/car.viv')
                self.assertEqual(members['fedata.eng'][1][24:40], GUID_PREFIX + last.encode())
                self.assertEqual(members['carp.txt'][1], performance(49 + count, 1, 1400))
                self.assertNotEqual((inputs / last / 'CAR.VIV').read_bytes(),
                                    (game / f'gamedata/carmodel/{last}/car.viv').read_bytes())

    def test_disappearing_one_does_not_remap_another(self):
        _, first = self.prepared(9)
        _, second = self.prepared(9, (1,))
        last = 'gamedata/carmodel/x008/car.viv'
        self.assertEqual((first / last).read_bytes(), (second / last).read_bytes())
        self.assertFalse((second / 'gamedata/carmodel/x001').exists())

    def test_duplicate_original_id_rejected_before_writes(self):
        with TemporaryDirectory() as name:
            inputs, game = fixture(Path(name), 3)
            spec = inputs / 'x001/addon.json'
            info = json.loads(spec.read_text())
            spec.write_text(json.dumps({**info, 'id': 'orig'}))
            with self.assertRaisesRegex(ValueError, 'duplicate new-car ID orig'):
                apply_addons(inputs, game)
            self.assertFalse((game / 'car-catalogue.tsv').exists())
            self.assertFalse((game / 'gamedata/carmodel/x001').exists())

    def test_tga_id_and_top_origin(self):
        header = bytearray(texture(256)[:18])
        header[0], header[17] = 3, 0x28
        pixels = b'\1\2\3\4' * 256 + b'\5\6\7\10' * 256 * 255
        normalized = canonical_texture(bytes(header) + b'id!' + pixels)
        self.assertEqual(normalized[:18], texture(256)[:17] + b'\x08')
        self.assertEqual(normalized[18:22], b'\5\6\7\10')
        self.assertEqual(normalized[-4:], b'\1\2\3\4')
        self.assertEqual(len(normalized), len(texture(256)))


if __name__ == '__main__':
    unittest.main()
