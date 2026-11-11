"""Read-only acceptance checks for the isolated NET-2H generated fixture."""
import hashlib
import json
from pathlib import Path
import re
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
FIXTURE = Path(sys.argv.pop(1)) if len(sys.argv) > 1 and not sys.argv[1].startswith('-') else ROOT / 'build/net2h-paired-fixture-v4'


class NativeFixtureTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.meta = json.loads((FIXTURE / 'evidence.json').read_text())
        cls.header = (FIXTURE / 'net2h_fixture.h').read_text()

    def test_pinned_inputs_and_outputs(self):
        self.assertEqual(self.meta['binary']['sha256'], '240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
        for key, name in [('generatedHeader', 'net2h_fixture.h'), ('mappedImage', 'guest-image.bin')]:
            data = (FIXTURE / name).read_bytes()
            self.assertEqual({'size': len(data), 'sha256': hashlib.sha256(data).hexdigest()}, self.meta[key])

    def test_full_native_wait_send_reply_return(self):
        body = self.header.split('inline void Methods::sub_4a6a10(', 1)[1].split('\n}\n', 1)[0]
        for pc in ['004a6a74', '004a6ab0', '004a6b60', '004a6b87', '004a6bf7', '004a6c12', '004a6c33', '004a6c3f']:
            self.assertIn('// '+pc+' ', body)
        self.assertNotIn('Poll::', body)
        for marker in ['Methods::sub_4f7030', 'Methods::sub_4f6640', 'Methods::sub_4a6440', 'Methods::sub_4a6c40']:
            self.assertIn(marker, self.header)
        self.assertIn('boundary(app,cpu,0x49ecf0)', self.header)

    def test_callers_and_real_argument_setup(self):
        expected = [1, 1, 15, 16, 23, 24, 31, 13, 3, 4, 5, 6]
        for role in ['host', 'client']:
            rows = [r for r in self.meta['calls'] if r['role'] == role]
            self.assertEqual([r['phase'] for r in rows], expected)
            self.assertEqual(int(rows[3]['callsite'], 16), 0x49bb07 if role == 'host' else 0x49bb83)
        self.assertEqual(self.meta['originalType4Callback'], '0x4a6c40')
        self.assertIn('does not materialize x86 return PC', self.meta['returnAddressWarning'])

    def test_no_semantic_replacement_or_unknown_instruction(self):
        self.assertNotIn('unsupportedInstruction(', self.header)
        self.assertNotRegex(self.header, r'net1::(?:phase1Admission|hostAck15Admission)')
        self.assertNotIn('cpu.terminate =', self.header)
        self.assertIn('observe(app,cpu,0x4a6b87)', self.header)
        self.assertIn('observe(app,cpu,0x4a6ab0)', self.header)

    def test_pe_image_preserves_bss_and_tables(self):
        data = (FIXTURE / 'guest-image.bin').read_bytes()
        self.assertEqual(len(data), 0x653000)
        self.assertEqual(struct.unpack_from('<I', data, 0x55eccc-0x400000)[0], 0x4a6c40)
        self.assertEqual(struct.unpack_from('<I', data, 0x566e94-0x400000)[0], 0x4f7030)
        self.assertEqual(data[0x7a22ba-0x400000:0x7a22da-0x400000], bytes(32))


if __name__ == '__main__':
    unittest.main()
