"""Check the build import path and the published reward-policy contract."""

from collections import Counter
from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest

from test_car_addons import apply_addons, fedata, model, performance, texture, viv
from addon_rewards import assign, compile_manifest, load_policy


class RewardPolicy(unittest.TestCase):
    def setUp(self):
        self.policy = load_policy()

    def test_published_assignments(self):
        # A policy version applies equally across machines and repository revisions.
        self.assertEqual(self.policy['weights'], [55, 35, 10])
        self.assertEqual(assign(self.policy, 'x001', 2, False), (0, [('F', 1, 4, 3, 15, 4, 1)]))
        self.assertEqual(assign(self.policy, 'x001', 0, True), (1, [('Q', 8, 511, 3, 15, 0, 6), ('Q', 8, 128, 3, 15, 0, 1)]))

    def test_all_groups_cover_three_tiers_and_are_bounded(self):
        for klass in range(3):
            for police in (False, True):
                counts = Counter()
                for i in range(1000):
                    tier, rows = assign(self.policy, f'x{i:03}', klass, police)
                    counts[tier] += 1
                    for event, modes, tracks, skills, variants, rank, count in rows:
                        if event == 'T':
                            self.assertIn(tracks, (1, 2, 4, 8, 16))
                            continue
                        self.assertGreaterEqual(tracks.bit_count(), count)
                        if tracks != 511:
                            self.assertLess(tracks, 256)
                        if event == 'F':
                            self.assertFalse(police)
                            self.assertLessEqual(rank, 4)
                            if variants != 15:
                                self.assertIn(variants, (2, 4))
                                self.assertEqual(modes, 1)
                        else:
                            self.assertEqual(event == 'Q', police)
                for tier, fraction in enumerate(self.policy['weights']):
                    self.assertLess(abs(counts[tier] / 10 - fraction), 6.0)

    def test_import_catalogues_extremes_and_stable_rewards(self):
        with TemporaryDirectory() as tmp, redirect_stdout(io.StringIO()):
            root = Path(tmp)
            shape = [(2, False), (2, True), (1, False), (1, True), (0, False), (0, True)]
            cases = [(count, shape) for count in (0, 1, 10, 49, 80)]
            cases.extend((80, [group]) for group in shape)
            for number, (count, mix) in enumerate(cases):
                with self.subTest(count=count, mix=mix):
                    case = root/f'case-{number}'
                    inputs, game = case/'addons', case/'game'
                    original = game/'gamedata/carmodel'
                    for i in range(16):
                        stock = original/f's{i:03}'
                        stock.mkdir(parents=True)
                        (stock/'car.viv').write_bytes(b'Stock fixture')
                    (game/'nfs3.ini').write_bytes(b'AllowHugeTextures=0\nOwnHeapLimitMb=32\n')
                    for i in reversed(range(count)):
                        identity = f'x{i:03}'
                        klass, police = mix[i % len(mix)]
                        pack = inputs/f'package-{count-i:02}'
                        pack.mkdir(parents=True)
                        (pack/'addon.json').write_text(json.dumps({
                            'schema':1, 'type':'new-car', 'id':identity, 'serial':80+i
                        }))
                        meta = bytearray(fedata(b'q', b'Car name', b'Red'))
                        struct.pack_into('<4H', meta, 10, klass, 3, 0, police)
                        viv(pack/'CAR.VIV', **{'car.fce':model(1.0), 'car00.tga':texture(256),
                                             'fedata.eng':bytes(meta), 'carp.txt':performance(1,1,1400)})
                    entries = apply_addons(inputs, game)
                    self.assertEqual(len(entries), count)
                    result = compile_manifest(entries)
                    self.assertEqual(result, compile_manifest(dict(reversed(list(entries.items())))))
                    retained = {k:v for i,(k,v) in enumerate(entries.items()) if i % 2}
                    for k, entry in retained.items():
                        single = compile_manifest({k:entry}).splitlines()[1:]
                        self.assertIn(b'\n'.join(single) + b'\n', result)
                        self.assertIn(b'\n'.join(single) + b'\n', compile_manifest(retained))
                    self.assertEqual(result, compile_manifest(entries))
                    if count == 80 and len(mix) == 1:
                        self.assertLess(len({tuple(assign(self.policy,k,v['class'],v['police'])[1])
                                             for k,v in entries.items()}), 80)
