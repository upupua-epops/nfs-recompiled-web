"""Audit harness integrity; no browser, guest state construction or database access."""
import hashlib
import json
from pathlib import Path
import re
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
FIXTURE = ROOT/'build/net4d4a-loading-fixture-v3'
REVIEW = ROOT/'local/net4d4a-review-v1'

class LoadingAudit(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.info = json.loads((FIXTURE/'evidence.json').read_text())
        cls.text = (FIXTURE/'net2h_fixture.h').read_text()

    def test_original_binary_and_independent_byte_audit(self):
        self.assertEqual(self.info['binary']['sha256'],
            '240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
        audit = json.loads((REVIEW/'native-byte-audit.json').read_text())
        binary = ROOT/'local/resource-audit-egqtxajs/patch-files/nfs3.exe'
        self.assertEqual(hashlib.sha256(binary.read_bytes()).hexdigest(), self.info['binary']['sha256'])
        sys.path.insert(0, str(ROOT/'disasm'))
        import pefile
        pe = pefile.PE(str(binary))
        for function in audit['functions'].values():
            for pc, raw, _ in function['asm']:
                encoded = bytes.fromhex(raw)
                self.assertEqual(pe.get_data(int(pc,16)-0x400000, len(encoded)), encoded)

        self.assertEqual(audit['verifiedInstructionCount'], 1121)
        self.assertEqual(len(audit['functions']), 17)
        self.assertEqual(self.info['instructionComparisons'], 50707)

    def test_existing_sources_and_admissions_unchanged(self):
        before = json.loads((REVIEW/'before.json').read_text())
        changed = [name for name, digest in before.items()
                   if hashlib.sha256((ROOT/name).read_bytes()).hexdigest() != digest]
        self.assertEqual(changed, [])
        for key, name in [('policy', 'experiments/net4d3/admission.h'),
                          ('controlSource', 'tests/net4d1_start.cpp')]:
            self.assertEqual(self.info[key]['sha256'],
                hashlib.sha256((ROOT/name).read_bytes()).hexdigest())

    def test_generated_artifact_identities(self):
        for key, name in [('generatedHeader', 'net2h_fixture.h'),
                          ('control', 'net4d4a_control.h'),
                          ('mappedImage', 'guest-image.bin')]:
            self.assertEqual(self.info[key]['sha256'],
                hashlib.sha256((FIXTURE/name).read_bytes()).hexdigest())
        self.assertEqual(self.info['wrapper']['sha256'],
            hashlib.sha256((ROOT/'scripts/prepare-net4d4a-fixture.py').read_bytes()).hexdigest())

    def test_component_instruction_ranges_and_calls(self):
        whole = self.text.split('inline void Methods::sub_49bab0(', 1)[1].split('\n}\n', 1)[0]
        fragment = self.text.split('inline void sourceLoopFragment(', 1)[1].split('\n}\n', 1)[0]
        instructions = lambda s: re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]', s)
        expected = [(pc, raw) for pc, raw in instructions(whole)
                    if 0x49bab0 <= int(pc, 16) < 0x49bac4
                    or 0x49bae3 <= int(pc, 16) < 0x49bb8b
                    or 0x49bc64 <= int(pc, 16) <= 0x49bc70]
        self.assertEqual(instructions(fragment), expected)
        self.assertNotIn('Methods::sub_444be0', fragment)
        self.assertNotIn('Methods::sub_44b170', fragment)
        for fn in ['439520', '439530', '49b800', '49b9b0']:
            self.assertIn('Methods::sub_'+fn+'(app, cpu)', fragment)
        self.assertEqual(fragment.count('net1::BarrierCallScope'), 2)
        self.assertNotIn('net4d3::Scope', fragment)
        self.assertNotRegex(self.text, r'registerMethod\([^\n]*sourceLoopFragment')
        self.assertTrue('sub_444be0(app, cpu)' in whole)

    def test_matrix_and_real_arrival_controls(self):
        for n in [2, 3, 4, 8]:
            result = json.loads((REVIEW/f'final-component-N{n}/result.json').read_text())
            self.assertTrue(result['pass'])
            loading = result['loading']
            self.assertFalse(loading['wholeLoadingExecuted'])
            if n == 2:
                self.assertEqual(len(loading['results']), 2)
            else:
                self.assertEqual(len(loading['pending']), n-1)
                self.assertTrue(all(x['queued'] == 6 for x in loading['pending']))
            for snapshot in loading['snapshots']:
                self.assertEqual(snapshot['integration']['calls'], 2)
                self.assertEqual(snapshot['integration']['exits'], 2)
                self.assertTrue(snapshot['integration']['closed'])
        whole = json.loads((REVIEW/'whole-N3/result.json').read_text())
        self.assertTrue(whole['pass'])
        self.assertIn('444be0', whole['loading']['boundary'])
        alternate = json.loads((REVIEW/'component-simultaneous-N3/result.json').read_text())
        self.assertTrue(alternate['pass'])
        self.assertEqual(alternate['loading']['arrival'], 'simultaneous')
        self.assertEqual(alternate['loading']['pending'], [])

if __name__ == '__main__':
    unittest.main()
