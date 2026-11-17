"""Read-only checks of NET-4E2 provenance and its deliberately closed coverage gate."""
import hashlib
import json
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REVIEW = ROOT / 'local/net4e2-review-v1'


class Runtime8Preparation(unittest.TestCase):
    def test_original_call_and_instructions(self):
        sys.path.insert(0, str(ROOT / 'disasm'))
        import pefile
        audit = json.loads((REVIEW / 'native-audit.json').read_text())
        binary = ROOT / audit['binary']
        self.assertEqual(hashlib.sha256(binary.read_bytes()).hexdigest(),
                         '240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
        pe = pefile.PE(str(binary))
        self.assertEqual(len(audit['functions']), 6)
        self.assertEqual(audit['count'], 315)
        for function in audit['functions'].values():
            for pc, raw, _ in function['instructions']:
                data = bytes.fromhex(raw)
                self.assertEqual(pe.get_data(int(pc, 16)-0x400000, len(data)), data)
        call = pe.get_data(0x4c56c7-0x400000, 5)
        self.assertEqual(call[0], 0xe8)
        self.assertEqual(0x4c56cc+struct.unpack('<i', call[1:])[0], 0x4a6a10)
        self.assertEqual(pe.get_data(0x4c56a9-0x400000, 10),
                         bytes.fromhex('ba08000000b81e000000'))

    def test_real_preparation_does_not_claim_runtime8(self):
        result = json.loads((REVIEW / 'n2-coverage-gate/result.json').read_text())
        self.assertTrue(result['fullStartComplete'])
        self.assertTrue(result['preparationPassed'])
        self.assertFalse(result['runtime8Acceptance'])
        self.assertFalse(result['pass'])
        self.assertEqual(len(result['loading']['snapshots']), 2)
        for endpoint in result['loading']['snapshots']:
            phases = endpoint['diagnosis']['phases']
            for phase in [5, 6]:
                self.assertEqual(phases[phase]['calls'], 1)
                self.assertEqual(phases[phase]['returns'], 1)
            for field in ['calls', 'returns', 'callbacks', 'requests', 'replies']:
                self.assertEqual(phases[8][field], 0)
            for field in ['timeoutBranches', 'inactivePeerBranches', 'cancelBranches']:
                self.assertEqual(endpoint['barriers']['waitOutcomes'][field], 0)
        for endpoint in result['loading']['nativeStateLogs']:
            self.assertEqual(len(endpoint['state']), 1)
            self.assertIn('result=0 pending=0 target=0 consumed=0 produced=4 paused=0 mode=4 submode=0',
                          endpoint['state'][0])

    def test_preexisting_files_preserved(self):
        before = json.loads((REVIEW / 'before.json').read_text())
        changed = [name for name, digest in before.items()
                   if not (ROOT/name).is_file()
                   or hashlib.sha256((ROOT/name).read_bytes()).hexdigest() != digest]
        self.assertEqual(changed, [])


if __name__ == '__main__':
    unittest.main()
