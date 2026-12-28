"""Physics classification fixtures without proprietary EA assets."""

from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import struct
from tempfile import TemporaryDirectory
import unittest
import warnings

from test_car_addons import apply_addons, fedata, model, read_viv, texture, viv
from addon_identities import REGISTRY, seed_registry
from addon_rewards import compile_manifest
from car_performance import REFERENCES, factory_scale, physical_fingerprint, physics_inputs


def carp(grade, mass, torque, cap, brake, grip):
    fields = {
        0: 1, 1: grade, 2: mass, 7: '-200,0,225,150,95,70', 8: '3,0,3.1,1.75,1.3,1',
        9: '.9,0,.96,.96,.96,.96', 10: ','.join([str(torque)] * 28),
        11: 3.4, 12: 900, 13: 6500, 14: cap, 15: cap, 18: brake,
        25: .5, 30: grip, 31: .002, 35: '245,45,17', 36: 65535,
    }
    return ''.join(f'{"Serial Number" if key == 0 else "Car Classification" if key == 1 else "Field"}({key})\n{value}\n'
                   for key, value in fields.items()).encode()


class PerformanceClassification(unittest.TestCase):
    def setUp(self):
        work = TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.disc = self.root / 'disc'
        specs = ((1350, 630, 100, 12, 3.7), (1500, 430, 83, 10, 3.3), (1750, 260, 69, 8, 2.9))
        for grade, ids in enumerate(REFERENCES):
            for car in ids:
                folder = self.disc / 'GAMEDATA/CARMODEL' / car.upper()
                folder.mkdir(parents=True)
                viv(folder / 'CAR.VIV', **{'carp.txt': carp(grade, *specs[grade])})
        self.package = self.root / 'addons/pack'
        self.package.mkdir(parents=True)
        self.descriptor = self.package / 'addon.json'
        self.spec = {'schema': 1, 'type': 'new-car', 'id': 'x040', 'serial': 133}
        self.descriptor.write_text(json.dumps(self.spec))

    def pack(self, performance, pixels=None, bounds=1.):
        original_label = bytearray(fedata(b'q', b'Fixture Driver', b'Red'))
        struct.pack_into('<4H', original_label, 10, 0, 3, 0, 0)
        other_language = bytearray(original_label)
        struct.pack_into('<H', other_language, 10, 1)
        image = texture(256)
        if pixels:
            image = image[:-1] + pixels
        viv(self.package / 'CAR.VIV', **{'car.fce': model(bounds), 'car00.tga': image,
            'carp.txt': performance, 'carpsim.txt': performance, 'fedata.eng': bytes(original_label),
            'fedata.fre': bytes(other_language)})

    def build(self, tag):
        game = self.root / tag
        (game / 'gamedata/carmodel/orig').mkdir(parents=True)
        (game / 'gamedata/carmodel/orig/car.viv').write_bytes(b'original marker')
        (game / 'nfs3.ini').write_text('AllowHugeTextures=0\nOwnHeapLimitMb=32\n')
        with redirect_stdout(io.StringIO()), warnings.catch_warnings(record=True) as messages:
            warnings.simplefilter('always')
            entry = apply_addons(self.package.parent, game, reference_disc=self.disc)['x040']
        return entry, read_viv(game / 'gamedata/carmodel/x040/car.viv'), messages

    def test_consolidation_requires_physics_change_review_and_retains_previous_challenge(self):
        weak = carp(0, 1750, 220, 68, 8, 2.9)
        strong = carp(0, 1280, 680, 100, 12.5, 3.8)
        self.pack(weak)
        original = (self.package / 'CAR.VIV').read_bytes()
        first, members, _ = self.build('first')
        for key in ('fedata.eng', 'fedata.fre'):
            self.assertEqual(struct.unpack_from('<H', members[key][1], 10)[0], 2)
        self.assertEqual(members['carp.txt'][1], weak.replace(b'(0)\n1\n', b'(0)\n133\n').replace(b'(1)\n0\n', b'(1)\n2\n'))
        self.assertEqual(members['carp.txt'][1], members['carpsim.txt'][1])
        self.assertEqual(physics_inputs(members), physics_inputs(read_viv(self.package / 'CAR.VIV')))
        self.assertEqual((self.package / 'CAR.VIV').read_bytes(), original)
        self.assertEqual(first['class'], 2)

        registry = self.root / REGISTRY
        before = registry.read_bytes()
        self.pack(weak, b'\xff')
        cosmetic, _, _ = self.build('cosmetic')
        self.assertEqual(first, cosmetic)
        self.assertEqual(registry.read_bytes(), before)

        self.pack(strong)
        pending, members, messages = self.build('pending')
        review = pending['performanceAssessment']
        self.assertEqual(pending['class'], 2)
        self.assertTrue(review['pending'])
        self.assertEqual(review['class'], 0)
        self.assertIn('physical parameters changed', ' '.join(str(message.message) for message in messages))
        self.assertEqual(registry.read_bytes(), before)
        self.assertEqual(compile_manifest({'x040':pending}), compile_manifest({'x040':first}))

        override = {'class': 'A', 'reason': 'Reviewed the drivetrain and confirmed the revised class',
                    'physicsSha256': review['physics']}
        self.descriptor.write_text(json.dumps({**self.spec, 'classificationOverride': override}))
        final, members, _ = self.build('reviewed')
        self.assertEqual(final['class'], 0)
        self.assertEqual(final['classification']['history'], [2])
        self.assertIn(b'~\tx040\tC\t1\t2\t0\n', compile_manifest({'x040':final}))
        self.assertEqual((final['id'], final['serial']), (first['id'], first['serial']))
        self.assertEqual(physics_inputs(members), physics_inputs(read_viv(self.package / 'CAR.VIV')))
        self.descriptor.write_text(json.dumps(self.spec))
        reopened, _, _ = self.build('reopened')
        self.assertEqual(final, reopened)

    def test_collision_envelope_change_is_separate_from_texture_changes(self):
        weak = carp(0, 1750, 220, 68, 8, 2.9)
        self.pack(weak)
        before, _, _ = self.build('before')
        self.pack(weak, bounds=1.2)
        after, _, messages = self.build('collision')
        self.assertEqual(before['class'], after['class'])
        self.assertNotEqual(before['classification']['physics'], after['classification']['physics'])
        self.assertIn('physical parameters changed', ' '.join(str(message.message) for message in messages))

    def test_docker_registry_round_trip_and_conflicting_build(self):
        self.pack(carp(0, 1750, 220, 68, 8, 2.9))
        first, _, _ = self.build('first-docker')
        host = self.root / 'host-identities.json'
        builder = self.root / REGISTRY
        empty = {'schema': 1, 'assignments': {}}
        first_manifest = {'schema': 1, 'newCars': {'x040': first}}
        seed_registry(host, first_manifest, built_from_registry=empty)
        self.assertEqual(host.read_bytes(), builder.read_bytes())
        snapshot = json.loads(host.read_bytes())

        self.pack(carp(0, 1280, 680, 100, 12.5, 3.8))
        pending, _, _ = self.build('pending-docker')
        self.descriptor.write_text(json.dumps({**self.spec, 'classificationOverride': {
            'class': 'A', 'reason': 'Reviewed the acceleration and braking after engine changes',
            'physicsSha256': pending['performanceAssessment']['physics'],
        }}))
        reviewed, _, _ = self.build('reviewed-docker')
        changed_manifest = {'schema': 1, 'newCars': {'x040': reviewed}}
        seed_registry(host, changed_manifest, built_from_registry=snapshot)
        self.assertEqual(host.read_bytes(), builder.read_bytes())
        self.assertEqual(json.loads(host.read_bytes())['classifications']['133']['history'], [2])
        seed_registry(host, changed_manifest, built_from_registry=snapshot)
        with self.assertRaisesRegex(ValueError, 'changed during the Docker build'):
            seed_registry(host, first_manifest, built_from_registry=snapshot)
        self.assertEqual(host.read_bytes(), builder.read_bytes())

    def test_factory_scale_and_manual_override_with_reason(self):
        scale = factory_scale(self.disc)
        for grade, features in scale.references.values():
            self.assertEqual(scale.grade(scale.score(features)), grade)
        self.pack(carp(0, 1750, 220, 68, 8, 2.9))
        self.descriptor.write_text(json.dumps({**self.spec, 'classificationOverride': {'class': 'B', 'reason': 'Verified special event performance'}}))
        override, _, _ = self.build('reviewed-override')
        self.assertEqual(override['class'], 1)
        self.assertEqual(override['performanceAssessment']['class'], 2)
        same_physics, _, _ = self.build('repeated-override')
        self.assertEqual(same_physics, override)
        self.pack(carp(0, 1280, 680, 100, 12.5, 3.8))
        pending, _, messages = self.build('stale-override')
        self.assertEqual(pending['classification'], override['classification'])
        self.assertEqual(pending['performanceAssessment']['class'], 0)
        self.assertTrue(pending['performanceAssessment']['pending'])
        self.assertIn('override does not review current physics', ' '.join(str(message.message) for message in messages))

    def test_equal_limits_and_declared_classes_can_produce_different_categories(self):
        scale = factory_scale(self.disc)
        weak = carp(0, 1750, 235, 86, 8, 2.9)
        strong = carp(0, 1280, 680, 86, 12.5, 3.8)
        weak_metrics = scale.classify(physics_inputs({'carp.txt': ('carp.txt', weak)}))
        strong_metrics = scale.classify(physics_inputs({'carp.txt': ('carp.txt', strong)}))
        self.assertEqual((weak_metrics['class'], strong_metrics['class']), (2, 0))

    def test_missing_array_slot_is_detected_even_when_numeric_estimate_is_unchanged(self):
        baseline = carp(0, 1750, 235, 86, 8, 2.9)
        unchanged = {'carp.txt': ('carp.txt', baseline)}
        edited = {'carp.txt': ('carp.txt', baseline.replace(b'225,150', b'225,,150'))}
        data = physics_inputs(unchanged)
        self.assertEqual(data, physics_inputs(edited))
        self.assertNotEqual(physical_fingerprint(unchanged, data), physical_fingerprint(edited, data))
