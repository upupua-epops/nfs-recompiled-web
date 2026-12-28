"""Tests for independently addressable optional cars. No EA assets."""

from contextlib import redirect_stdout
from hashlib import sha256
import io
import json
from shutil import copytree
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest
import warnings

from test_car_addons import apply_addons, fedata, model, performance, read_viv, texture, viv, write_viv
from addon_identities import REGISTRY, seed_registry
from addon_rewards import compile_manifest
from new_car_addons import CAPACITY, GUID_PREFIX, canonical_texture
from track_addons import pack_shpi, refpack_literals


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

    def test_performance_class_disagreement_warns_without_rewriting_classes(self):
        with TemporaryDirectory() as name, redirect_stdout(io.StringIO()):
            inputs, game = fixture(Path(name), 2)
            archive = inputs / 'x001/CAR.VIV'
            members = read_viv(archive)
            members['carp.txt'] = ('carp.txt', performance(1, 2, 1400))
            members['carpsim.txt'] = ('carpsim.txt', performance(1, 0, 1401).replace(b'\n', b'\r\n'))
            archive.write_bytes(write_viv(members))
            source = archive.read_bytes()
            with warnings.catch_warnings(record=True) as notices:
                warnings.simplefilter('always')
                additions = apply_addons(inputs, game)
            self.assertCountEqual([str(item.message) for item in notices], [
                'x001 (Original-name collision) carp.txt: class C disagrees with FEDATA class B',
                'x001 (Original-name collision) carpsim.txt: class A disagrees with FEDATA class B',
            ])
            self.assertEqual(additions['x001']['class'], 1)
            self.assertEqual(archive.read_bytes(), source)
            staged = read_viv(game / 'gamedata/carmodel/x001/car.viv')
            self.assertEqual(staged['carp.txt'][1], performance(51, 2, 1400))
            self.assertEqual(staged['carpsim.txt'][1], performance(51, 0, 1401).replace(b'\n', b'\r\n'))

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

    def test_loading_slides_are_optional_and_keyed_by_id(self):
        _, stock = self.prepared(4)
        with TemporaryDirectory() as name:
            inputs, game = fixture(Path(name), 4)
            slides = {}
            for car_id, pixel in (('x001', b'\x00\xf8'), ('x002', b'\xe0\x07')):
                bitmap = struct.pack('<IHH8x', 0x78, 640, 480) + pixel * (640 * 480)
                slides[car_id] = refpack_literals(pack_shpi([(b'back', bitmap)]))
                (inputs / car_id / 'loading.qfs').write_bytes(slides[car_id])
            with redirect_stdout(io.StringIO()):
                additions = apply_addons(inputs, game)
            for car_id, payload in slides.items():
                asset = f'fedata/art/slides/addon-{car_id}.qfs'
                self.assertEqual(additions[car_id]['loadingSlide'], asset)
                self.assertEqual((game / asset).read_bytes(), payload)
            self.assertNotIn('loadingSlide', additions['x003'])
            self.assertFalse((game / 'fedata/art/slides/-1_00.qfs').exists())
            original = json.loads((stock / 'vehicle-addons.json').read_text())
            updated = json.loads((game / 'vehicle-addons.json').read_text())
            self.assertEqual(updated['sha256'], original['sha256'])

    def test_loading_slide_rejects_invalid_payload_before_writes(self):
        with TemporaryDirectory() as name:
            inputs, game = fixture(Path(name), 2)
            (inputs / 'x001/loading.qfs').write_bytes(b'\x10\xfb\x09\x60\x28\xfc')
            with self.assertRaisesRegex(ValueError, 'RefPack length'):
                apply_addons(inputs, game)
            self.assertFalse((game / 'gamedata/carmodel/x001').exists())
            self.assertFalse((inputs.parent / REGISTRY).exists())

    def test_disappearing_one_does_not_remap_another(self):
        _, first = self.prepared(9)
        _, second = self.prepared(9, (1,))
        last = 'gamedata/carmodel/x008/car.viv'
        self.assertEqual((first / last).read_bytes(), (second / last).read_bytes())
        self.assertFalse((second / 'gamedata/carmodel/x001').exists())

    @staticmethod
    def declare(package, **changes):
        descriptor = package / 'addon.json'
        descriptor.write_text(json.dumps({**json.loads(descriptor.read_text()), **changes}))

    def test_collisions_avoid_stock_reserved_and_free_declared_ids(self):
        with TemporaryDirectory() as name, redirect_stdout(io.StringIO()):
            inputs, game = fixture(Path(name), 6)
            for package, car_id in zip(sorted(inputs.iterdir()), ('orig', 'a001', 'x004', 'x004', 'z000')):
                self.declare(package, id=car_id)
            bitmap = struct.pack('<IHH8x', 0x78, 640, 480) + b'\0\0' * (640 * 480)
            slide = refpack_literals(pack_shpi([(b'back', bitmap)]))
            (inputs / 'x004/loading.qfs').write_bytes(slide)
            resolved = apply_addons(inputs, game)
            by_serial = {row['serial']: row for row in resolved.values()}
            self.assertEqual([by_serial[i]['id'] for i in range(51, 56)],
                             ['z001', 'z002', 'x004', 'z003', 'z000'])
            self.assertEqual((game / 'gamedata/carmodel/orig/car.viv').read_bytes(), b'stock car')
            self.assertEqual(by_serial[54]['declaredId'], 'x004')
            self.assertEqual(by_serial[54]['effectiveId'], 'z003')
            self.assertEqual(by_serial[54]['loadingSlide'], 'fedata/art/slides/addon-z003.qfs')
            self.assertEqual((game / by_serial[54]['loadingSlide']).read_bytes(), slide)
            normalized = read_viv(game / 'gamedata/carmodel/z003/car.viv')
            self.assertEqual(normalized['fedata.eng'][1][:4], b'z003')
            self.assertEqual(normalized['fedata.eng'][1][24:40], GUID_PREFIX + b'z003')
            self.assertEqual(normalized['carp.txt'][1], performance(54, 1, 1400))
            self.assertIn(b'z003 auto\n', (game / 'car-catalogue.tsv').read_bytes())
            self.assertIn(b'\tz003\t', compile_manifest(resolved))

    def test_seed_remove_add_rename_texture_and_reinstall(self):
        with TemporaryDirectory() as name, redirect_stdout(io.StringIO()):
            root = Path(name)
            inputs, pristine = fixture(root, 3)

            def build(variant):
                game = root / variant
                copytree(pristine, game)
                entries = apply_addons(inputs, game)
                return game, entries

            legacy_rewards = compile_manifest({
                'x002': {'name': 'Original-name collision', 'class': 1, 'police': False}})
            seed_registry(root / REGISTRY, {'schema': 1, 'newCars': {'x002': {'id': 'x002', 'serial': 52}}})
            self.declare(inputs / 'x001', id='x002')
            first, active = build('first')
            self.assertEqual(active['z000']['serial'], 51)
            self.assertEqual(active['x002']['serial'], 52)
            self.assertEqual(compile_manifest({'x002': active['x002']}), legacy_rewards)
            initial = (root / REGISTRY).read_bytes()

            (inputs / 'x002').rename(root / 'removed')
            self.declare(inputs / 'x001', id='x003')
            _, active = build('removed-build')
            self.assertEqual(set(active), {'z000'})
            self.assertEqual((root / REGISTRY).read_bytes(), initial)

            (root / 'removed').rename(inputs / '000-reinstalled')
            copytree(inputs / 'x001', inputs / 'zz-new')
            self.declare(inputs / 'zz-new', id='z000', serial=53)
            car = inputs / '000-reinstalled/CAR.VIV'
            members = read_viv(car)
            img = members['car00.tga'][1]
            members['car00.tga'] = ('car00.tga', img[:-1] + b'\x01')
            car.write_bytes(write_viv(members))
            second, active = build('second')
            self.assertEqual({cid: row['serial'] for cid, row in active.items()},
                             {'z000': 51, 'x002': 52, 'z001': 53})
            self.assertEqual(compile_manifest({'x002': active['x002']}), legacy_rewards)
            self.assertNotEqual((first / 'gamedata/carmodel/x002/car.viv').read_bytes(),
                                (second / 'gamedata/carmodel/x002/car.viv').read_bytes())
            self.assertEqual((first / 'gamedata/carmodel/z000/car.viv').read_bytes(),
                             (second / 'gamedata/carmodel/z000/car.viv').read_bytes())

    def test_fresh_collisions_resolve_by_serial_in_either_directory_order(self):
        with TemporaryDirectory() as name, redirect_stdout(io.StringIO()):
            root = Path(name)
            for i in range(2):
                inputs, game = fixture(root / str(i), 3)
                self.declare(inputs / 'x002', id='x001')
                if i:
                    (inputs / 'x002').rename(inputs / 'first')
                entries = apply_addons(inputs, game)
                self.assertEqual({cid: row['serial'] for cid, row in entries.items()},
                                 {'x001': 51, 'z000': 52})

    def test_duplicates_by_serial_still_fail_before_staging(self):
        with TemporaryDirectory() as name:
            root = Path(name)
            inputs, game = fixture(root, 3)
            self.declare(inputs / 'x002', serial=51)
            with self.assertRaisesRegex(ValueError, 'duplicate serial 51'):
                apply_addons(inputs, game)
            self.assertFalse((game / 'car-catalogue.tsv').exists())
            self.assertFalse((root / REGISTRY).exists())

    def test_registry_rejects_conflicting_seed_without_changes(self):
        with TemporaryDirectory() as name:
            registry = Path(name) / REGISTRY
            seed_registry(registry, {'schema': 1, 'newCars': {'x002': {'id': 'x002', 'serial': 52}}})
            original = registry.read_bytes()
            with self.assertRaisesRegex(ValueError, 'duplicate effective ID'):
                seed_registry(registry, {'schema': 1, 'newCars': {'x002': {'id': 'x002', 'serial': 53}}})
            with self.assertRaisesRegex(ValueError, 'already has effective ID'):
                seed_registry(registry, {'schema': 1, 'newCars': {'x003': {'id': 'x003', 'serial': 52}}})
            self.assertEqual(registry.read_bytes(), original)

    def test_eighty_colliding_addons_keep_classes_and_empty_catalogue_keeps_registry(self):
        with TemporaryDirectory() as name, redirect_stdout(io.StringIO()):
            root = Path(name)
            inputs, game = fixture(root, 81)
            for serial, package in enumerate(sorted(inputs.iterdir()), 51):
                self.declare(package, id='orig')
                archive = package / 'CAR.VIV'
                members = read_viv(archive)
                metadata = bytearray(members['fedata.eng'][1])
                struct.pack_into('<4H', metadata, 10, serial % 3, 3, 0, serial % 2)
                members['fedata.eng'] = ('fedata.eng', metadata)
                archive.write_bytes(write_viv(members))
            new_game = root / 'empty-game'
            copytree(game, new_game)
            entries = apply_addons(inputs, game)
            self.assertEqual(len(entries), 80)
            self.assertEqual(set(entries), {f'z{i:03}' for i in range(80)})
            self.assertEqual({(row['class'], row['police']) for row in entries.values()},
                             {(klass, police) for klass in range(3) for police in (True, False)})
            self.assertEqual(compile_manifest(entries).count(b'\n'), 241)
            registry = (root / REGISTRY).read_bytes()
            inputs.rename(root / 'retired')
            self.assertEqual(apply_addons(inputs, new_game), {})
            self.assertEqual((root / REGISTRY).read_bytes(), registry)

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
