"""NET-2L diagnostic coverage; no production Continue admission or UI replay."""
from pathlib import Path
import hashlib
import json
import struct
import unittest

ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT / 'build/net2l-continue-fixture-v1'
RESULTS = ROOT / 'local/net2l-paired-final-v2/results.json'


class ContinueComponent(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.meta = json.loads((FIXTURE / 'evidence.json').read_text())
        cls.header = (FIXTURE / 'net2h_fixture.h').read_text()

    def test_pinned_binary_and_generated_inputs(self):
        self.assertEqual(self.meta['binary']['sha256'],
            '240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
        for key, file in [('generatedHeader', 'net2h_fixture.h'),
                          ('mappedImage', 'guest-image.bin')]:
            raw = (FIXTURE / file).read_bytes()
            self.assertEqual(self.meta[key],
                dict(size=len(raw), sha256=hashlib.sha256(raw).hexdigest()))
        image = (FIXTURE / 'guest-image.bin').read_bytes()
        for pc in [0x4c588d, 0x4c58af, 0x4c59f0, 0x4c5a0c]:
            at = pc - 0x400000
            self.assertEqual(image[at], 0xe8)
            self.assertEqual(pc+5+struct.unpack_from('<i', image, at+1)[0], 0x4a6a10)

    def test_exact_continue_sites_and_real_intermediate_functions(self):
        self.assertTrue(self.meta['continueChain'])
        self.assertFalse(self.meta['commonAdmission'])
        self.assertIn('not a UI/race replay', self.meta['scope'])
        sites = [(c['role'], c['phase'], c['callsite']) for c in self.meta['calls']]
        self.assertEqual(sites, [('host', 9, '0x4c588d'), ('client', 9, '0x4c59f0'),
                                ('host', 1, '0x4c58af'), ('client', 1, '0x4c5a0c')])
        for address in ['0x42d800', '0x436d40', '0x42d940']:
            self.assertIn(address, self.meta['functions'])
        for pc in ['004c58a5', '004c5a02', '00436d4b', '0042d950', '0042d996']:
            self.assertIn('// '+pc+' ', self.header)
        for unsupported in ['net1::barrierAdmission(', 'unsupportedInstruction(']:
            self.assertNotIn(unsupported, self.header)

    def test_original_roundtrip_and_asymmetric_retention(self):
        pairs = json.loads(RESULTS.read_text())
        self.assertEqual(len(pairs), 40)
        self.assertEqual(sum(p['scenario'] == 'retention9' for p in pairs), 20)
        for pair in pairs:
            for role, result in pair['roles'].items():
                self.assertEqual(result['code'], 0)
                rows = result['records']
                self.assertEqual([r['phase'] for r in rows if r['event'] == 'NET2H-COMPLETE'], [9, 1])
                callback_pc = '0x4a6c8b' if role == 'host' else '0x4a6ccd'
                self.assertEqual([r['phase'] for r in rows if r.get('pc') == callback_pc], [9, 1])
                wire = [r for r in pair['wire'] if r['role'] == role]
                self.assertEqual([r['bytes'] for r in wire], ['000404000900', '000404000100'])
                t = next(r for r in rows if r['event'] == 'NET2H-TRANSPORT')
                self.assertEqual((t['tx'], t['rx'], t['consumed'], t['queued']), (12, 12, 12, 0))
                p = next(r for r in rows if r['event'] == 'NET2H-PASS')
                self.assertTrue(p['nativeClockUnchanged'])
                self.assertGreaterEqual(p['guards'], 17)
                if pair['scenario'] == 'retention9':
                    b = next(r for r in rows if r['event'] == 'NET2H-BLOCKED')
                    self.assertEqual((b['phase'], b['queued'], b['consumed'], b['depth']),
                                     (9, 6, 0, 1) if role == 'host' else (1, 6, 6, 1))
                    self.assertGreaterEqual(b['pendingWithBytes'], 512)
                    self.assertGreater(b['waiting'], 0)

    def test_no_implicit_production_extension(self):
        # NET-2M explicitly opts in. Historical Startup/Runtime8 generation must
        # still omit all four Continue contexts even when its header is linked.
        import importlib.util
        spec=importlib.util.spec_from_file_location('net2i',ROOT/'scripts/net2i_profile.py')
        module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
        source=ROOT/'build/modern-glide3-game-generation-1080-v1/nfs3hp.30.cpp'
        adapted=module.scope_calls(source.read_text(),30,True)
        for address in ['0x4c588d', '0x4c58af', '0x4c59f0', '0x4c5a0c']:
            self.assertNotIn('BarrierCallScope net2i_scope(app,cpu,'+address,adapted)
        self.assertNotIn('CallKind::Continue',adapted)
        header = (ROOT / 'experiments/net1/barrier_admission.h').read_text()
        self.assertIn('0x4c56c7,30,8', header)


if __name__ == '__main__':
    unittest.main()
