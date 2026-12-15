"""Check the build import path and the published reward-policy contract."""

from collections import Counter
from contextlib import redirect_stdout
import io
import json
from pathlib import Path
from shutil import copytree
import struct
from tempfile import TemporaryDirectory
import unittest

from test_car_addons import apply_addons, fedata, model, performance, texture, viv
from addon_rewards import assign, compile_manifest, load_policy, new_conditions


class RewardPolicy(unittest.TestCase):
    def setUp(self):
        self.policy = load_policy()

    def test_published_vehicle_identity_and_conditions_are_frozen(self):
        supra = {'name':'Toyota Supra RZ', 'class':2, 'police':False}
        honda = {'name':'Honda S2000', 'class':2, 'police':False}
        result = compile_manifest({'a003':supra, 'a002':honda}).decode('ascii')
        self.assertIn('\ta003\t1\t2\nK\t4\t511\t3\t15\t0\t1\n', result)
        self.assertIn('\ta002\t1\t0\nF\t1\t1\t3\t15\t4\t1\n', result)
        self.assertEqual(compile_manifest({'a003':{**supra, 'class':0}}),
                         compile_manifest({'a003':supra}))
        with self.assertRaisesRegex(ValueError, 'reserved'):
            compile_manifest({'a002':supra})
        with self.assertRaisesRegex(ValueError, 'published ID'):
            compile_manifest({'z003':supra})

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
                    inputs, stock = case/'addons', case/'stock'
                    original = stock/'gamedata/carmodel'
                    for i in range(16):
                        vehicle = original/f's{i:03}'
                        vehicle.mkdir(parents=True)
                        (vehicle/'car.viv').write_bytes(b'Stock fixture')
                    (stock/'nfs3.ini').write_bytes(b'AllowHugeTextures=0\nOwnHeapLimitMb=32\n')
                    for i in reversed(range(count)):
                        identity = f'x{i:03}'
                        klass, police = mix[i % len(mix)]
                        pack = inputs/f'package-{count-i:02}'
                        pack.mkdir(parents=True)
                        (pack/'addon.json').write_text(json.dumps({
                            'schema':1, 'type':'new-car', 'id':identity, 'serial':80+i
                        }))
                        meta = bytearray(fedata(b'q', f'Car {i}'.encode(), b'Red'))
                        struct.pack_into('<4H', meta, 10, klass, 3, 0, police)
                        viv(pack/'CAR.VIV', **{'car.fce':model(1.0), 'car00.tga':texture(256),
                                             'fedata.eng':bytes(meta), 'carp.txt':performance(1,1,1400)})
                    entries = apply_addons(inputs, copytree(stock, case/'game'))
                    self.assertEqual(len(entries), count)
                    result = compile_manifest(entries)
                    self.assertEqual(result, compile_manifest(dict(reversed(list(entries.items())))))
                    retained = {k:v for i,(k,v) in enumerate(entries.items()) if i % 2}
                    for k, entry in retained.items():
                        single = compile_manifest({k:entry}).splitlines()[1:]
                        self.assertIn(b'\n'.join(single) + b'\n', result)
                        self.assertIn(b'\n'.join(single) + b'\n', compile_manifest(retained))
                    # Reinstall into a fresh package after removing half the inputs,
                    # then put them back under a different folder order.
                    removed = case/'removed'
                    removed.mkdir()
                    for i, pack in enumerate(sorted(inputs.glob('package-*'))):
                        if i % 2 == 0:
                            pack.rename(removed/pack.name)
                    subset = apply_addons(inputs, copytree(stock, case/'subset'))
                    self.assertEqual(compile_manifest(subset),
                                     compile_manifest({key: entries[key] for key in subset}))
                    for i, pack in enumerate(sorted(removed.iterdir(), reverse=True)):
                        pack.rename(inputs/f'reinstalled-{i:02}')
                    reinstalled = apply_addons(inputs, copytree(stock, case/'reinstalled'))
                    self.assertEqual(result, compile_manifest(reinstalled))
                    self.assertEqual(len({tuple(new_conditions(k,v['class'],v['police'])[1])
                                          for k,v in entries.items()}), count)
