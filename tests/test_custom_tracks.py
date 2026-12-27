import json
from pathlib import Path
import shutil
import struct
import sys
from tempfile import TemporaryDirectory
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from custom_tracks import import_tracks


class CustomTrackImports(unittest.TestCase):
    def setUp(self):
        area = TemporaryDirectory()
        self.addCleanup(area.cleanup)
        self.root = Path(area.name)
        self.tracks = self.root / 'tracks'
        self.tracks.mkdir()

    def fixture(self, number, section=b'test section', variants=()):
        folder = self.tracks / f'fixture-{number}'
        world = folder / 'world'
        world.mkdir(parents=True)
        definition = {
            'schema': 1, 'source': f'test:fixture-{number}', 'id': 'same',
            'name': f'Fixture {number}', 'author': 'Test', 'license': 'Test fixture',
            'engineProfile': 6, 'sourceSlot': 63, 'variants': list(variants),
        }
        (folder / 'track.json').write_text(json.dumps(definition))
        for name in ('TR3F.FRD', 'TR3F.COL', 'TR3F.CCM', 'TR3F0.QFS',
                     '3TR3F.HRZ', 'SIMHTS.DAT', 'SKY.FSH', 'SPEEDSF.BIN'):
            (world / name).write_bytes(section)
        (world / 'TR3F.FRD').write_bytes(b'\x35\x01\xef\xbe' + bytes(32) + section)
        (world / 'TR3F.COL').write_bytes(b'COLL' + struct.pack('<III', 11, 16 + len(section), 0) + section)
        (world / 'TR3F0.QFS').write_bytes(b'SHPI' + bytes(12) + section)
        return folder

    def build(self, output):
        directory = self.root / output
        import_tracks(self.tracks, directory)
        return {row['source']: row for row in
                json.loads((directory / 'catalogue.json').read_bytes())['addons']}

    def test_reordering_removal_reinstall_and_revision(self):
        first = self.fixture(1)
        self.fixture(2)
        original = self.build('first')
        self.assertEqual(original['test:fixture-1']['id'], 'same')
        self.assertNotEqual(original['test:fixture-2']['id'], 'same')
        self.assertEqual(len(list((self.root / 'first' / 'objects').iterdir())), 4)
        self.assertIn('tr06.frd', original['test:fixture-1']['files'])
        first.rename(self.tracks / 'reordered')
        self.assertEqual(self.build('reordered'), original)
        shutil.rmtree(self.tracks / 'reordered')
        self.assertEqual(self.build('removed')['test:fixture-2'], original['test:fixture-2'])
        self.fixture(1, b'new track revision')
        changed = self.build('updated')['test:fixture-1']
        self.assertEqual(changed['id'], original['test:fixture-1']['id'])
        self.assertNotEqual(changed['revision'], original['test:fixture-1']['revision'])

    def test_boundary(self):
        for number in range(55):
            self.fixture(number)
        self.assertEqual(len(self.build('full')), 55)
        self.fixture(55)
        with self.assertRaisesRegex(ValueError, 'exceeds 64 circuits'):
            self.build('overflow')
        self.assertFalse((self.root / 'overflow').exists())

    def test_original_revision_uses_stock_archives_without_addons(self):
        data = self.root / 'game'
        stock = self.root / 'stock'
        for index in range(9):
            directory = data / 'gamedata/tracks' / f'trk{index:03x}'
            directory.mkdir(parents=True)
            (directory / f'tr{index:02x}.frd').write_bytes(bytes(32))
            (directory / 'sky.fsh').write_bytes(b'original sky')
        self.tracks.rmdir()
        absent = self.root / 'absent'
        import_tracks(self.tracks, absent, data, stock)
        absent_catalogue = json.loads((absent / 'catalogue.json').read_bytes())
        self.assertEqual(len(absent_catalogue['originals']), 9)
        self.assertEqual(absent_catalogue['addons'], [])
        self.assertFalse((self.root / 'track-identities.json').exists())
        self.tracks.mkdir()
        output = self.root / 'plain'
        import_tracks(self.tracks, output, data, stock)
        plain = json.loads((output / 'catalogue.json').read_bytes())
        self.assertEqual(plain, absent_catalogue)
        self.assertEqual(len(plain['originals']), 9)
        self.assertEqual(plain['addons'], [])
        replacement = Path('gamedata/tracks/trk002/sky.fsh')
        (stock / replacement).parent.mkdir(parents=True)
        (stock / replacement).write_bytes((data / replacement).read_bytes())
        (data / replacement).write_bytes(b'high resolution sky')
        with_hd = self.root / 'hd'
        import_tracks(self.tracks, with_hd, data, stock)
        self.assertEqual(json.loads((with_hd / 'catalogue.json').read_bytes()), plain)

    def test_incomplete_variant_and_symlink(self):
        folder = self.fixture(1, variants=('mirror',))
        with self.assertRaisesRegex(ValueError, 'missing tr3f1.qfs'):
            self.build('incomplete')
        (folder / 'world/tr3f1.qfs').symlink_to(folder / 'world/TR3F0.QFS')
        with self.assertRaisesRegex(ValueError, 'unexpected entry'):
            self.build('symlink')


if __name__ == '__main__':
    unittest.main()
