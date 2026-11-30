#!/usr/bin/env python3
"""Exercise track add-on contracts without third-party assets."""

from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import struct
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
from track_addons import apply_track_addons, merge_texture_archive, pack_shpi, refpack, refpack_literals, shpi


def bitmap(kind=0x7e, edge=2, value=0):
    return struct.pack('<IHH8x', kind, edge, edge) + bytes([value]) * (
        edge * edge * (4 if kind == 0x7d else 2))

def archive(records):
    return pack_shpi(list(records.items()))


class TrackAddons(unittest.TestCase):
    def test_pack_and_preserve_stock_ids(self):
        original = {b'0000': bitmap(), b'0001': bitmap(value=22), b'0002': bitmap(value=33)}
        add_on = {b'0003': bitmap(), b'0001': bitmap(0x78, 256, 55), b'0000': bitmap(edge=512, value=66)}
        encode = lambda records: refpack_literals(archive(records))
        output, proof = merge_texture_archive(encode(original), encode(add_on), True)
        textures = dict(shpi(refpack(output)))
        self.assertEqual(list(textures), list(original))
        self.assertEqual(textures, {b'0000': add_on[b'0000'], b'0001': add_on[b'0001'], b'0002': original[b'0002']})
        self.assertEqual(proof, {'excludedImages': ['0003'], 'stockImages': ['0002'],
                                 'images': {'78:256x256': 1, '7e:512x512': 1}})
        for length in range(225):
            arbitrary = bytes(range(length))
            self.assertEqual(refpack(refpack_literals(arbitrary)), arbitrary)

    def test_repeated_image_names_keep_the_original_slots(self):
        original = [(b'0001', bitmap()), (b'0002', bitmap()), (b'0001', bitmap())]
        updated = [(b'0001', bitmap(value=9)), (b'0002', bitmap()), (b'0001', bitmap(value=15))]
        result, _ = merge_texture_archive(pack_shpi(original), pack_shpi(updated), False)
        self.assertEqual(shpi(result), updated)
        with self.assertRaisesRegex(ValueError, 'ambiguous repeated SHPI name'):
            merge_texture_archive(pack_shpi(original), pack_shpi([updated[0], updated[2], updated[1]]), False)

    def test_reject_unreviewed_format(self):
        standard = archive({b'TEST': bitmap()})
        for malformed in (
            archive({b'TEST': bitmap(0x7b)}),
            archive({b'TEST': bitmap(edge=1024)}),
            archive({b'TEST': bitmap()[:-1]}),
        ):
            with self.assertRaises(ValueError):
                merge_texture_archive(standard, malformed, False)

    def test_optional_input_conflicts_and_removal(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            source = root / 'addons'
            prepared = root / 'game'
            track = prepared / 'gamedata/tracks/trk000'
            track.mkdir(parents=True)
            (track.parent / 'trk001').mkdir()
            original = archive({b'SUND': bitmap(0x7d)})
            edited = archive({b'SUND': bitmap(0x7d, 256)})
            (track / 'sky.fsh').write_bytes(original)
            (track / 'tr00.frd').write_bytes(b'original FRD')
            self.assertEqual(apply_track_addons(source, prepared, root / 'host'), ())
            source.mkdir()
            self.assertEqual(apply_track_addons(source, prepared, root / 'host'), ())
            for replacement in ('A', 'B'):
                package = source / replacement
                package.mkdir()
                (package / 'addon.json').write_text(
                    json.dumps({'schema': 1, 'type': 'replace-track', 'target': 'trk000'}))
                (package / 'sky.fsh').write_bytes(edited)
            with self.assertRaisesRegex(ValueError, 'duplicate replacement for trk000'):
                apply_track_addons(source, prepared, root / 'host')
            self.assertEqual((track / 'sky.fsh').read_bytes(), original)
            (source / 'B').rename(root / 'unused')
            with redirect_stdout(io.StringIO()):
                files = apply_track_addons(source, prepared, root / 'host')
            self.assertEqual(files, ['gamedata/tracks/trk000/tr00.frd'])
            self.assertEqual((track / 'sky.fsh').read_bytes(), edited)
            self.assertEqual((root / 'host/gamedata/tracks/trk000/sky.fsh').read_bytes(), original)
            self.assertEqual((track / 'tr00.frd').read_bytes(), b'original FRD')
            source.rename(root / 'removed')
            new_assets = root / 'original'
            new_assets.mkdir()
            restored = new_assets / 'gamedata/tracks/trk000'
            restored.mkdir(parents=True)
            (restored / 'sky.fsh').write_bytes(original)
            self.assertEqual(apply_track_addons(source, new_assets, root / 'other-host'), ())
            self.assertEqual((restored / 'sky.fsh').read_bytes(), original)
            self.assertFalse((new_assets / 'track-addons.json').exists())


if __name__ == '__main__':
    unittest.main()
