"""Check that the IPX ABI adapter changes only the pinned translated calls."""

import importlib.util
from pathlib import Path
import re
import sys
import unittest

SCRIPTS = Path(__file__).resolve().parents[1] / 'scripts'
sys.path.insert(0, str(SCRIPTS))
spec = importlib.util.spec_from_file_location('net_ipx2_profile', SCRIPTS / 'prepare-net-ipx2-profile.py')
profile = importlib.util.module_from_spec(spec)
spec.loader.exec_module(profile)

SETUP = ('    // 004f5d69  e8e2e00300             -call 0x533e50\n'
         '    cpu.esp -= 4;\n'
         '    sub_533e50(app, cpu);')
READ = SETUP.replace('004f5d69', '004f6060').replace('e8e2e00300', 'e8ebdd0300')


class NetIpx2Profile(unittest.TestCase):
    def test_only_the_two_pinned_ioctlsocket_thunks_change(self):
        other_call = SETUP.replace('004f5d69', '004f6123')
        controls = SETUP + '\n' + READ
        source = controls + '\n' + other_call
        expected = controls.replace('sub_533e50(', 'sub_533dfc(') + '\n' + other_call
        self.assertEqual(profile.adapt_socket_controls(source), expected)

    def test_missing_changed_or_duplicated_anchor_is_rejected(self):
        for source in ('', SETUP, READ, SETUP + '\n' + READ.replace('e8ebdd0300', 'e8ebdd0301'),
                       SETUP + '\n' + SETUP + '\n' + READ):
            with self.subTest(source=source), self.assertRaises(ValueError):
                profile.adapt_socket_controls(source)

    def test_discovery_checkpoints_only_add_bounded_observations(self):
        for part, pcs in profile.CHECKPOINTS.items():
            with self.subTest(part=part):
                source = ''.join(f'    // {pc:08x}  original\n' for pc in pcs)
                derived = profile.observe_discovery(source, part)
                for pc in pcs:
                    limit = 384 if pc in (0x4a6b60, 0x4a6c33, 0x4a6c8b, 0x4a6ccd) else 4
                    self.assertIn(
                        f'observed.fetch_add(1, std::memory_order_relaxed) < {limit})\n'
                        f'            netipx1::discoveryCheckpoint(app, cpu, 0x{pc:x});', derived)
                self.assertEqual(derived.count('netipx1::discoveryCheckpoint'), len(pcs))
                body = derived.removeprefix('#include <atomic>\n#include "guest.h"\n')
                self.assertEqual(re.sub(r'    \{\n.*?    \}\n', '', body, flags=re.S), source)
                if pcs:
                    with self.assertRaises(ValueError):
                        profile.observe_discovery(source.replace(f'{pcs[0]:08x}', '00000000'), part)

    def test_tick_wait_scopes_preserve_original_calls_and_join_provenance(self):
        calls = ('    // 0051446f  e8ac32fdff             -call 0x4e7720\n'
                 '    cpu.esp -= 4;\n    sub_4e7720(app, cpu);\n'
                 '    // 0051328e  e88d44fdff             -call 0x4e7720\n'
                 '    cpu.esp -= 4;\n    sub_4e7720(app, cpu);\n'
                 '    // 00514551  e83aecffff             -call 0x513190\n'
                 '    cpu.esp -= 4;\n    sub_513190(app, cpu);\n')
        derived = profile.observe_tick_wait(calls, 'nfs3hp.49.cpp')
        self.assertEqual(derived.count('IpxWaitPurpose::Discovery'), 1)
        self.assertEqual(derived.count('IpxWaitPurpose::Connect'), 1)
        self.assertEqual(derived.count('ClientJoinScope trace'), 1)
        restored = re.sub(r'    \{\n        netipx1::(?:DiscoveryWaitScope|ClientJoinScope) trace[^\n]*\n'
                          r'        cpu.esp -= 4;\n        (sub_[a-f0-9]+\(app, cpu\);)\n    \}',
                          r'    cpu.esp -= 4;\n    \1', derived)
        self.assertEqual(restored, calls)
        with self.assertRaises(ValueError):
            profile.observe_tick_wait(calls.replace('e88d44fdff', 'e88d44fdf0'), 'nfs3hp.49.cpp')
        with self.assertRaises(ValueError):
            profile.observe_tick_wait(calls.replace('e83aecffff', 'e83becffff'), 'nfs3hp.49.cpp')

    def test_provider_setup_scope_keeps_native_tick_call(self):
        call = ('    // 0051d63f  e8dca0fcff             -call 0x4e7720\n'
                '    cpu.esp -= 4;\n    sub_4e7720(app, cpu);\n')
        derived = profile.observe_tick_wait(call, 'nfs3hp.51.cpp')
        self.assertEqual(derived.count('IpxWaitPurpose::PeerSetup'), 1)
        self.assertEqual(derived.count('sub_4e7720(app, cpu);'), 1)
        with self.assertRaises(ValueError):
            profile.observe_tick_wait(call.replace('e8dca0fcff', 'e8dca0fcfe'), 'nfs3hp.51.cpp')

    def test_lobby_admission_keeps_native_poll(self):
        call = ('    // 0049e929  e8827c0000             -call 0x4a65b0\n'
                '    cpu.esp -= 4;\n    sub_4a65b0(app, cpu);\n')
        self.assertEqual(profile.admit_lobby_join(call),
                         '    netipx1::lobbyJoinCheckpoint(app, cpu);\n' + call)
        with self.assertRaises(ValueError):
            profile.admit_lobby_join(call.replace('0049e929', '0049e89b'))

    def test_start_scope_only_wraps_the_pinned_phase_one_and_source_calls(self):
        body = '    cpu.esp -= 4;\n    sub_4a6a10(app, cpu);\n'
        first = '    // 0049acb1  e85abd0000             -call 0x4a6a10\n' + body
        second = '    // 0049acc0  e84bbd0000             -call 0x4a6a10\n' + body
        host_source = '    // 0049bb07  e804af0000             -call 0x4a6a10\n' + body
        client_source = '    // 0049bb83  e888ae0000             -call 0x4a6a10\n' + body
        host_distribution = '    // 0049bc3b  e8d0ad0000             -call 0x4a6a10\n' + body
        client_distribution = '    // 0049bc5c  e8afad0000             -call 0x4a6a10\n' + body
        complete = '    // 0049acea  e821bd0000             -call 0x4a6a10\n' + body
        other = first.replace('0049acb1', '0049acf1')
        source = first + second + host_source + client_source + host_distribution + client_distribution + complete + other
        patched = profile.admit_barriers(source, 'nfs3hp.25.cpp')
        self.assertEqual(patched.count('BarrierScope scope'), 7)
        self.assertEqual(patched.count('sub_4a6a10(app, cpu);'), 8)
        self.assertTrue(patched.endswith(other))
        with self.assertRaises(ValueError):
            profile.admit_barriers(source.replace('e84bbd0000', 'e84bbd0001'), 'nfs3hp.25.cpp')
        scene = '    // 00474cae  e85d1d0300             -call 0x4a6a10\n' + body
        config = ('    // 004c556e  e89d14feff             -call 0x4a6a10\n' + body +
                  '    // 004c56c7  e84413feff             -call 0x4a6a10\n' + body +
                  '    // 004c588d  e87e11feff             -call 0x4a6a10\n' + body +
                  '    // 004c58af  e85c11feff             -call 0x4a6a10\n' + body +
                  '    // 004c58cc  e83f11feff             -call 0x4a6a10\n' + body +
                  '    // 004c590c  e8ff10feff             -call 0x4a6a10\n' + body +
                  '    // 004c594c  e8bf10feff             -call 0x4a6a10\n' + body +
                  '    // 004c5a0c  e8ff0ffeff             -call 0x4a6a10\n' + body +
                  '    // 004c5f05  e8060bfeff             -call 0x4a6a10\n' + body +
                  '    // 004c5f9e  e86d0afeff             -call 0x4a6a10\n' + body +
                  '    // 004c6429  e8e205feff             -call 0x4a6a10\n' + body +
                  '    // 004c64c8  e84305feff             -call 0x4a6a10\n' + body)
        self.assertEqual(profile.admit_barriers(scene, 'nfs3hp.21.cpp').count('BarrierScope scope'), 1)
        summary = '    // 0044e4f4  e817850500             -call 0x4a6a10\n' + body
        self.assertEqual(profile.admit_barriers(summary, 'nfs3hp.15.cpp').count('BarrierScope scope'), 1)
        with self.assertRaises(ValueError):
            profile.admit_barriers(summary.replace('e817850500', 'e817850501'), 'nfs3hp.15.cpp')
        cancellation = '    // 004c5991  e87a10feff             -call 0x4a6a10\n' + body
        patched = profile.admit_barriers(config + cancellation, 'nfs3hp.30.cpp')
        self.assertEqual(patched.count('BarrierScope scope'), 12)
        self.assertTrue(patched.endswith(cancellation))
        for encoding in ('e87e11feff', 'e85c11feff', 'e83f11feff', 'e8ff10feff', 'e8bf10feff', 'e8ff0ffeff'):
            with self.assertRaises(ValueError):
                profile.admit_barriers(config.replace(encoding, encoding[:-1] + 'e'), 'nfs3hp.30.cpp')


if __name__ == '__main__':
    unittest.main()
