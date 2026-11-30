"""Optional vehicle import and catalog identity tests using synthetic data."""

import contextlib
import io
import json
from pathlib import Path
import struct
import sys
from tempfile import TemporaryDirectory
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from car_addons import (FCE_HEADER, FCE_TABLES, apply_addons, read_viv, write_viv)


def viv(path, **members):
    path.write_bytes(write_viv({name: (name, data) for name, data in members.items()}))


def model(size):
    header = bytearray(FCE_HEADER)
    struct.pack_into('<III', header, 4, 1, 1, 1)
    struct.pack_into('<6I', header, 16, *(sum(FCE_TABLES[:i]) for i in range(6)))
    struct.pack_into('<f', header, 0x28, size)
    struct.pack_into('<I', header, 0xf8, 12)
    for index in range(12):
        for offset, value in ((0x3fc, bool(index)), (0x4fc, not index),
                              (0x5fc, bool(index)), (0x6fc, not index)):
            struct.pack_into('<I', header, offset + index * 4, value)
    return bytes(header) + bytes(sum(FCE_TABLES))


def texture(edge):
    header = bytearray(18)
    header[2] = 2
    struct.pack_into('<HHB', header, 12, edge, edge, 32)
    return bytes(header) + bytes(edge * edge * 4)


def performance(serial, slot, mass):
    return f'Serial Number(0)\n{serial}\nCar Classification(1)\n{slot}\nmass [kg](2)\n{mass}\n'.encode()


def fedata(identity, label, colour):
    identity = bytearray(identity * 40)
    struct.pack_into('<H', identity, 4, 9)
    values = [label] * 3 + [b''] * 27 + [colour] * 10
    offsets, data = [], bytearray()
    for value in values:
        offsets.append(207 + len(data))
        data.extend(value + b'\0')
    return bytes(identity) + struct.pack('<5BH40I', 10, 10, 10, 10, 5, 40, *offsets) + data


class VehicleAddonsTest(unittest.TestCase):
    def setUp(self):
        self.temp = TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        root = Path(self.temp.name)
        self.stock, self.inputs = root / 'stock', root / 'addons'
        self.car = self.stock / 'gamedata/carmodel/cout/car.viv'
        self.car.parent.mkdir(parents=True)
        self.ini = self.stock / 'nfs3.ini'
        self.ini.write_bytes(b'AllowHugeTextures=0\nOwnHeapLimitMb=32\n')
        viv(self.car, **{'car.fce': model(1.0), 'car00.tga': texture(256),
                         'carp.txt': performance(15, 1, 1675), 'fedata.eng': fedata(b'a', b'EA', b'White'),
                         'car.bnk': b'original'})

    def addon(self, folder, target='cout', edge=512, kind='replace-car'):
        root = self.inputs / folder
        root.mkdir(parents=True)
        (root / 'addon.json').write_text(json.dumps({'schema': 1, 'type': kind, 'target': target}))
        viv(root / 'CAR.VIV', **{'car.fce': model(2.0), 'car00.tga': texture(edge),
                                 'carp.txt': performance(99, 2, 1590), 'car.bnk': b'addon',
                                 'fedata.eng': fedata(b'b', b'Renamed', b'Blue')})

    def test_optional_and_unsupported(self):
        marker = self.stock / 'vehicle-addons.json'
        original = self.car.read_bytes()
        apply_addons(self.inputs, self.stock)
        self.inputs.mkdir()
        apply_addons(self.inputs, self.stock)
        self.addon('new', kind='new-track')
        self.addon('missing', target='walm')
        output = io.StringIO()
        with contextlib.redirect_stdout(output):
            apply_addons(self.inputs, self.stock)
        self.assertIn('new track catalog entries', output.getvalue())
        self.assertIn('absent from the original catalog', output.getvalue())
        self.assertEqual(self.car.read_bytes(), original)
        self.assertFalse(marker.exists())

    def test_identity_and_shared_gameplay_assets(self):
        self.addon('valid')
        before = read_viv(self.car)
        with contextlib.redirect_stdout(io.StringIO()):
            apply_addons(self.inputs, self.stock)
        after = read_viv(self.car)
        self.assertEqual(after['carp.txt'][1], performance(15, 1, 1590))
        self.assertEqual(after['car.fce'][1], model(2.0))
        self.assertEqual(after['car00.tga'][1], texture(512))
        self.assertEqual(after['car.bnk'][1], b'addon')
        catalog = after['fedata.eng'][1]
        self.assertEqual(catalog[:40], before['fedata.eng'][1][:40])
        self.assertIn(b'EA\0', catalog)
        self.assertIn(b'Blue\0', catalog)
        self.assertNotIn(b'Renamed\0', catalog)
        manifest = json.loads((self.stock / 'vehicle-addons.json').read_text())
        self.assertEqual(manifest['files'], ['gamedata/carmodel/cout/car.viv', 'nfs3.ini'])
        self.assertEqual(len(manifest['sha256']), 64)
        self.assertEqual(self.ini.read_bytes(), b'AllowHugeTextures=1\nOwnHeapLimitMb=64\n')

    def test_bad_texture_and_duplicates_are_rejected_before_writes(self):
        original = self.car.read_bytes()
        self.addon('too-large', edge=1024)
        with self.assertRaisesRegex(ValueError, '1024x1024'):
            apply_addons(self.inputs, self.stock)
        self.addon('second')
        with self.assertRaisesRegex(ValueError, 'duplicate replacement for cout'):
            apply_addons(self.inputs, self.stock)
        self.assertEqual(self.car.read_bytes(), original)
        self.assertEqual(self.ini.read_bytes(), b'AllowHugeTextures=0\nOwnHeapLimitMb=32\n')


if __name__ == '__main__':
    unittest.main()
