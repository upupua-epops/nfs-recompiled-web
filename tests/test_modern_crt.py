"""CRT evidence regressions; these do not claim to emulate pending instructions."""
from pathlib import Path
import struct
import sys
import unittest

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / 'scripts'), str(ROOT / 'disasm'), str(ROOT)]
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from modern_crt_evidence import inspect_dispatch
from disasm.module import _unknown


class CrtEvidence(unittest.TestCase):
    def setUp(self):
        self.decoder = Cs(CS_ARCH_X86, CS_MODE_32)
        self.decoder.detail = True

    def fixture(self, selector=15):
        # Synthetic table: one fatal slot, all other slots ordinary FDIV/RET.
        memory = bytearray(0x400)
        memory[:10] = bytes.fromhex('83ec2cff248500010000')
        memory[0x100:0x200] = struct.pack('<64I', *[0x220 if i == 1 else 0x200 for i in range(64)])
        memory[0x200:0x206] = bytes.fromhex('d8f083c42cc3')
        memory[0x220:0x225] = bytes.fromhex('83c42ccd06')
        memory[0x300:0x30a] = b'\xb8' + struct.pack('<I', selector) + b'\xe8' + struct.pack('<i', -0x30a)
        return memory

    def analyze(self, memory):
        return inspect_dispatch(self.decoder, lambda a, n: memory[a:a+n], 0, [(0x300, 0x305)])

    def test_constant_call_does_not_remove_other_fatal_slots(self):
        result = self.analyze(self.fixture())
        self.assertEqual(result['verifiedDirectCalls'][0]['selector'], 15)
        self.assertNotIn('interrupt', result['verifiedDirectCalls'][0])
        fatal = [s for s in result['slots'] if 'interrupt' in s]
        self.assertEqual([(s['selector'], s['softwareVector'], s['stackReservationReleased']) for s in fatal], [(1, 6, 44)])

    def test_call_selecting_interrupt_is_retained_as_such(self):
        call = self.analyze(self.fixture(1))['verifiedDirectCalls'][0]
        self.assertEqual(call['interrupt'], '0x223')

    def test_out_of_range_and_unverified_call_are_rejected(self):
        with self.assertRaisesRegex(ValueError, 'outside'):
            self.analyze(self.fixture(64))
        memory = self.fixture()
        memory[0x305] = 0xe9  # JMP is not CALL.
        with self.assertRaisesRegex(ValueError, 'Unverified'):
            self.analyze(memory)

    def test_changed_interrupt_vector_is_not_silently_accepted(self):
        memory = self.fixture()
        memory[0x224] = 5
        with self.assertRaisesRegex(ValueError, 'fatal dispatch'):
            self.analyze(memory)

    def test_every_pending_family_still_generates_a_fatal_pc_diagnostic(self):
        # Synthetic encodings; no original executable bytes are embedded here.
        for blob in ['c400', 'dd30', 'dd20', 'cd06']:
            instruction = next(self.decoder.disasm(bytes.fromhex(blob), 0x401000))
            with self.subTest(instruction=instruction.mnemonic):
                generated = _unknown(instruction)
                self.assertEqual(generated, [f'x86::unsupportedInstruction(0x00401000, "{instruction.mnemonic} {instruction.op_str}");'])

    @unittest.skipUnless((ROOT / 'local/web-data-modern/nfs3.exe').exists(), 'Pinned local inputs unavailable')
    def test_pinned_tables_and_immediate_callers(self):
        from disasm import pefile
        from modern_inputs import verify_inputs
        paths = verify_inputs(ROOT / 'local/web-data-modern', ROOT / 'nfs3hp')
        expected_indices = [n for n in range(64) if n % 8 in (1, 3)]
        for name, base, entry, calls in [
                ('nfs3.exe', 0x400000, 0x526aeb, [(0x51f3b1, 0x51f3b6), (0x51f3ea, 0x51f3ef), (0x523407, 0x52340c)]),
                ('voodoo2a.dll', 0xaa3200, 0xaa827f, [(0xaa7977, 0xaa797c)])]:
            with self.subTest(module=name):
                image = pefile.PE(str(paths[name]))
                try:
                    image.relocate_image(base)
                    result = inspect_dispatch(self.decoder, lambda a, n: image.get_data(a-base, n), entry, calls)
                    self.assertEqual([s['selector'] for s in result['slots'] if 'interrupt' in s], expected_indices)
                    for call in result['verifiedDirectCalls']:
                        self.assertEqual(call['selector'], 15)
                        self.assertNotIn('interrupt', call)
                finally:
                    image.close()


if __name__ == '__main__':
    unittest.main()
