"""Provenance and coverage checks for the isolated native bootstrap diagnosis."""
import hashlib
import json
import struct
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
REVIEW = ROOT / 'local/net4e2a-review-v1'


class NativeBootstrap(unittest.TestCase):
    def test_native_audit_and_threshold(self):
        sys.path.insert(0, str(ROOT/'disasm'))
        import pefile
        audit = json.loads((REVIEW/'native-audit.json').read_text())
        binary = ROOT/audit['binary']
        self.assertEqual(hashlib.sha256(binary.read_bytes()).hexdigest(),
                         '240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
        pe = pefile.PE(str(binary))
        self.assertEqual(audit['functionCount'], 26)
        self.assertEqual(audit['instructionCount'], 2230)
        for function in audit['functions'].values():
            for pc, raw, _ in function['instructions']:
                data = bytes.fromhex(raw)
                self.assertEqual(pe.get_data(int(pc, 16)-0x400000, len(data)), data)
        # Original reset writes 32; the caller adds another 32, then signed JGE
        # rejects <=64. This is not a global constant to lower in a harness.
        self.assertEqual(pe.get_data(0x4c5553-0x400000, 10),
                         bytes.fromhex('c705cc367d0020000000'))
        self.assertEqual(pe.get_data(0x4c55f8-0x400000, 3), bytes.fromhex('83c220'))
        self.assertEqual(pe.get_data(0x4c5602-0x400000, 2), bytes.fromhex('0f8d'))
        call = pe.get_data(0x4c56c7-0x400000, 5)
        self.assertEqual(call[0], 0xe8)
        self.assertEqual(0x4c56cc+struct.unpack('<i', call[1:])[0], 0x4a6a10)

    def test_original_worker_caller_fragment(self):
        sys.path.insert(0, str(ROOT/'disasm'))
        import pefile
        fixture = ROOT/'build/net4e2a-fixture-final-v1'
        manifest = json.loads((fixture/'evidence.json').read_text())
        pe = pefile.PE(str(ROOT/'local/resource-audit-egqtxajs/patch-files/nfs3.exe'))
        instructions = manifest['inputWorkerCaller']['instructions']
        self.assertEqual(len(instructions), 6)
        self.assertEqual(instructions[0][0], '004b5d44')
        self.assertEqual(instructions[-1][0], '004b5d5a')
        for pc, raw in instructions:
            data = bytes.fromhex(raw)
            self.assertEqual(pe.get_data(int(pc, 16)-0x400000, len(data)), data)
        for field, filename in [('generatedHeader', 'net2h_fixture.h'),
                                ('control', 'net4d4a_control.h')]:
            self.assertEqual(hashlib.sha256((fixture/filename).read_bytes()).hexdigest(),
                             manifest[field]['sha256'])
        control = (fixture/'net4d4a_control.h').read_text()
        self.assertNotIn('invoke(0x4c67a0', control)
        self.assertNotIn('case 20:', control)

    def test_negative_matrix_has_no_fabricated_runtime8(self):
        matrix = json.loads((REVIEW/'final-matrix.json').read_text())
        self.assertEqual([row['N'] for row in matrix], [2, 3, 4, 8])
        for row in matrix:
            self.assertEqual(row['exit'], 2)
            self.assertTrue(row['setupPassed'])
            self.assertFalse(row['runtime8Reached'])
            result = json.loads((REVIEW/row['directory']/'result.json').read_text())
            self.assertEqual(len(result['nativeInputSamples']), row['N'])
            for peer in result['nativeInputSamples']:
                first, started, last = peer['states']
                self.assertEqual(first['inputWorker'], 0)
                self.assertNotEqual(started['inputWorker'], 0)
                self.assertNotEqual(last['inputEvent'], 0)
                self.assertGreater(last['clock128'], first['clock128'])
                for key, expected in [('counts', [1, 0, 0, 0, 0, 0, 0]),
                                      ('producer', 4), ('consumer', 0),
                                      ('players', 0), ('worldTicks', 0),
                                      ('lastPauseCursor', 32), ('timerRegistered', 0),
                                      ('pending', 0), ('target', 0), ('vmDepth', 1)]:
                    self.assertEqual(last[key], expected)
            for endpoint in result['loading']['snapshots']:
                for phase in [5, 6]:
                    self.assertEqual(endpoint['diagnosis']['phases'][phase]['calls'], 1)
                    self.assertEqual(endpoint['diagnosis']['phases'][phase]['returns'], 1)
                for field in ['calls', 'returns', 'callbacks', 'requests', 'replies']:
                    self.assertEqual(endpoint['diagnosis']['phases'][8][field], 0)

    def test_whole_start_continuation_stops_at_explicit_ui_boundary(self):
        for peer in [0, 1]:
            text = (REVIEW/f'final-whole-loading-N2/N4D5B{peer}.log').read_text()
            self.assertIn('NET4D1-UNAVAILABLE pc=0x444be0 eax=0x115', text)
            self.assertIn('Methods::sub_49acd0', text)
            self.assertIn('Aborted(native code called abort())', text)
            self.assertNotIn('NET4E1-STATE', text)

    def test_original_loading_ui_reaches_unbound_real_driver_contract(self):
        sys.path.insert(0, str(ROOT/'disasm'))
        import pefile
        pe = pefile.PE(str(ROOT/'local/resource-audit-egqtxajs/patch-files/nfs3.exe'))
        audit = json.loads((REVIEW/'native-ui-audit.json').read_text())
        self.assertEqual(audit['instructionCount'], 443)
        for function in audit['functions'].values():
            for pc, raw, _ in function['instructions']:
                data = bytes.fromhex(raw)
                self.assertEqual(pe.get_data(int(pc, 16)-0x400000, len(data)), data)
        descriptor = pe.get_data(0x4f8450-0x400000, 8)
        self.assertEqual(int.from_bytes(descriptor[4:], 'little'), 0x9ef96c)
        self.assertEqual(pe.get_string_at_rva(int.from_bytes(descriptor[:4], 'little')-0x400000),
                         b'_THRASH_setstate@8')
        fixture = ROOT/'build/net4e2a-fixture-native-ui-v1'
        self.assertTrue(json.loads((fixture/'evidence.json').read_text())['loadingUiIncluded'])
        for peer in [0, 1]:
            text = (REVIEW/f'native-ui-whole-loading-N2/N4D5B{peer}.log').read_text()
            self.assertNotIn('NET4D1-UNAVAILABLE pc=0x444be0', text)
            self.assertIn('[guest-call] Unregistered target=0x00000000', text)
            for function in ['431900', '4da4a0', '452020', '443a90', '444a80', '444be0']:
                self.assertIn('Methods::sub_'+function, text)

    def test_existing_sources_preserved(self):
        before = json.loads((REVIEW/'before.json').read_text())
        changed = [p for p, h in before.items() if not (ROOT/p).is_file()
                   or hashlib.sha256((ROOT/p).read_bytes()).hexdigest() != h]
        self.assertEqual(changed, [])


if __name__ == '__main__':
    unittest.main()
