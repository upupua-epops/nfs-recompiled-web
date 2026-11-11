"""Pinned profile checks; these do not establish a real multiplayer handshake."""
from pathlib import Path
import re
import unittest
import importlib.util
import sys

ROOT = Path(__file__).resolve().parents[1]

class Net1Profile(unittest.TestCase):
    def test_host_ack15_admission_has_one_reversible_host_anchor(self):
        sys.path.insert(0,str(ROOT/'scripts'))
        spec=importlib.util.spec_from_file_location('net2e_adapter',ROOT/'scripts/prepare-net1-address-profile.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        path=ROOT/'build/modern-glide3-game-generation-1080-v1/nfs3hp.27.cpp'
        if not path.exists():self.skipTest('Verified generation unavailable')
        original=path.read_text();adapted=adapter.adapt_host_ack15_admission(original)
        self.assertEqual(adapted.count('net1::hostAck15Admission('),1)
        self.assertIn('net1::hostAck15Admission(app,cpu,0x4a6ab0);',adapted)
        self.assertEqual(re.sub(r'^    net1::hostAck15Admission[^\n]*\n','',adapted,flags=re.M).removeprefix('#include "guest.h"\n'),original)
        with self.assertRaises(ValueError):adapter.adapt_host_ack15_admission(original.replace('004a6ab0  8d1436','004a6ab0  8d1536'))

    def test_host_ack15_composes_without_changing_phase1_or_original_instructions(self):
        sys.path.insert(0,str(ROOT/'scripts'))
        spec=importlib.util.spec_from_file_location('net2e_adapter',ROOT/'scripts/prepare-net1-address-profile.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        path=ROOT/'build/modern-glide3-game-generation-1080-v1/nfs3hp.27.cpp'
        if not path.exists():self.skipTest('Verified generation unavailable')
        original=path.read_text();phase1=adapter.adapt_phase1_admission(original)
        combined=adapter.adapt_host_ack15_admission(phase1)
        self.assertEqual(combined.count('net1::phase1Admission('),2)
        self.assertEqual(re.sub(r'^    net1::hostAck15Admission[^\n]*\n','',combined,flags=re.M),phase1)

    def test_phase1_admission_has_exactly_two_reversible_anchors(self):
        sys.path.insert(0,str(ROOT/'scripts'))
        spec=importlib.util.spec_from_file_location('net2c_adapter',ROOT/'scripts/prepare-net1-address-profile.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        path=ROOT/'build/modern-glide3-game-generation-1080-v1/nfs3hp.27.cpp'
        if not path.exists():self.skipTest('Verified generation unavailable')
        original=path.read_text();adapted=adapter.adapt_phase1_admission(original)
        self.assertEqual(adapted.count('net1::phase1Admission('),2)
        self.assertEqual(re.sub(r'^    net1::phase1Admission[^\n]*\n','',adapted,flags=re.M).removeprefix('#include "guest.h"\n'),original)
        with self.assertRaises(ValueError):adapter.adapt_phase1_admission(original.replace('004a6ab0  8d1436','004a6ab0  8d1437'))

    def test_transition_observers_preserve_instructions(self):
        sys.path.insert(0,str(ROOT/'scripts'))
        spec=importlib.util.spec_from_file_location('net2b_adapter',ROOT/'scripts/prepare-net1-address-profile.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        folder=ROOT/'build/modern-glide3-game-generation-1080-v1'
        if not folder.exists():self.skipTest('Verified generation unavailable')
        for part in [18,25,27,30,42]:
            original=(folder/f'nfs3hp.{part}.cpp').read_text();observed=adapter.adapt_transition(original,part)
            self.assertEqual(re.sub(r'^    net1::transitionCheckpoint[^\n]*\n','',observed,flags=re.M).removeprefix('#include "guest.h"\n'),original)
        with self.assertRaises(ValueError):adapter.adapt_transition(original.replace('004f6640  53','004f6640  52'),42)

    def test_lobby_trace_preserves_every_native_instruction(self):
        sys.path.insert(0,str(ROOT/'scripts'))
        spec=importlib.util.spec_from_file_location('net2a_adapter',ROOT/'scripts/prepare-net1-address-profile.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        folder=ROOT/'build/modern-glide3-game-generation-1080-v1'
        if not folder.exists():self.skipTest('Verified Modern generation unavailable')
        for part in [25,26,27]:
            source=(folder/f'nfs3hp.{part}.cpp').read_text();observed=adapter.adapt_lobby(source,part)
            stripped=re.sub(r'^    net1::lobbyCheckpoint[^\n]*\n','',observed,flags=re.M)
            self.assertEqual(stripped.removeprefix('#include "guest.h"\n'),source)
        with self.assertRaises(ValueError):adapter.adapt_lobby(source.replace('004a60e0  51','004a60e0  52'),27)

    def test_join_admission_is_one_verified_boundary(self):
        sys.path.insert(0,str(ROOT/'scripts'))
        spec=importlib.util.spec_from_file_location('net1_join_adapter',ROOT/'scripts/prepare-net1-address-profile.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        source=ROOT/'build/modern-glide3-game-generation-1080-v1/nfs3hp.25.cpp'
        if not source.exists():self.skipTest('Verified Modern generation unavailable')
        original=source.read_text();adapted=adapter.adapt_join_admission(original)
        self.assertEqual(adapted.count('    net1::joinAdmission(app,cpu);\n'),1)
        self.assertEqual(adapted.replace('    net1::joinAdmission(app,cpu);\n',''),original)
        with self.assertRaises(ValueError):adapter.adapt_join_admission(original.replace('e8827c0000','e800000000'))

    def test_receive_observations_preserve_instructions(self):
        sys.path.insert(0,str(ROOT/'scripts'))
        spec=importlib.util.spec_from_file_location('net1_rx_adapter',ROOT/'scripts/prepare-net1-address-profile.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        folder=ROOT/'build/modern-glide3-game-generation-1080-v1'
        if not folder.exists():self.skipTest('Verified Modern generation unavailable')
        for part in [42,27,49]:
            original=(folder/f'nfs3hp.{part}.cpp').read_text()
            observed=adapter.adapt_receive(original,part)
            stripped=re.sub(r'^    net1::receiveCheckpoint[^\n]*\n','',observed,flags=re.M)
            self.assertEqual(stripped.removeprefix('#include "guest.h"\n'),original)
        with self.assertRaises(ValueError):adapter.adapt_receive(original.replace('005126f0','005126ff'),49)

    def test_socket_setup_adapter_is_one_verified_callsite(self):
        sys.path.insert(0,str(ROOT/'scripts'))
        spec=importlib.util.spec_from_file_location('net1_address_adapter',ROOT/'scripts/prepare-net1-address-profile.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        source=ROOT/'build/modern-glide3-game-generation-1080-v1/nfs3hp.42.cpp'
        if not source.exists():self.skipTest('Local verified Modern generation unavailable')
        text=source.read_text();fixed=adapter.adapt_socket_setup(text)
        replacement=('    // NET-1 ABI adapter: socket, FIONBIO, pointer -> actual ioctlsocket thunk.\n'
                     '    sub_533dfc(app, cpu);')
        self.assertEqual(fixed.count(replacement),1)
        self.assertEqual(fixed.replace(replacement,'    sub_533e50(app, cpu);'),text)
        with self.assertRaises(ValueError):adapter.adapt_socket_setup(text.replace('e820d90300','e800000000'))

    def test_join_observations_do_not_change_native_instructions(self):
        sys.path.insert(0,str(ROOT/'scripts'))
        spec=importlib.util.spec_from_file_location('net1_address_adapter',ROOT/'scripts/prepare-net1-address-profile.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        folder=ROOT/'build/modern-glide3-game-generation-1080-v1'
        if not folder.exists():self.skipTest('Local verified Modern generation unavailable')
        for part in [25,42]:
            original=(folder/f'nfs3hp.{part}.cpp').read_text()
            traced=adapter.adapt_join(original,part)
            stripped=re.sub(r'^    net1::joinCheckpoint[^\n]*\n','',traced,flags=re.M)
            self.assertEqual(stripped.removeprefix('#include "guest.h"\n'),original)

    def test_address_adapter_is_confined_to_one_callsite(self):
        sys.path.insert(0,str(ROOT/'scripts'))
        spec=importlib.util.spec_from_file_location('net1_address_adapter',ROOT/'scripts/prepare-net1-address-profile.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        folder=ROOT/'build/modern-glide3-game-generation-1080-v1'
        if not folder.exists():self.skipTest('Local verified Modern generation unavailable')
        source=(folder/'nfs3hp.42.cpp').read_text();fixed=adapter.adapt_converter(source)
        replacement=('    // NET-1 ABI adapter: one string argument -> actual inet_addr thunk.\n'
                     '    sub_533df0(app, cpu);')
        self.assertEqual(fixed.count(replacement),1)
        self.assertEqual(fixed.replace(replacement,'    sub_533dfc(app, cpu);'),source)
        with self.assertRaises(ValueError):adapter.adapt_converter(source.replace('e83cc70300','e800000000'))

    def test_address_callback_trace_is_read_only(self):
        sys.path.insert(0,str(ROOT/'scripts'))
        spec=importlib.util.spec_from_file_location('net1_address_adapter',ROOT/'scripts/prepare-net1-address-profile.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        source=ROOT/'build/modern-glide3-game-generation-1080-v1/nfs3hp.11.cpp'
        if not source.exists():self.skipTest('Local verified Modern generation unavailable')
        text=source.read_text();traced=adapter.adapt_callback(text)
        stripped=re.sub(r'^    net1::addressCheckpoint[^\n]*\n','',traced,flags=re.M)
        self.assertEqual(stripped.removeprefix('#include "guest.h"\n'),text)

    def test_default_client_is_not_enabled(self):
        cmake=(ROOT/'CMakeLists.txt').read_text()
        self.assertIn('option(NFS_NET1 "Isolated NET-1 virtual Winsock lobby experiment" OFF)',cmake)
        web=(ROOT/'cmake/Web.cmake').read_text()
        self.assertIn('if(NFS_NET1 AND NFS_GLIDE3_PERSISTENT_STORAGE)',web)
        main=(ROOT/'experiments/modern-glide3/game_preview.cpp').read_text()
        self.assertIn('#ifdef NFS_NET1\n        net1::install(app);\n#endif',main)

    def test_registered_imports_match_pinned_constructor(self):
        source=ROOT/'build/modern-glide3-game-generation-1080-v1/nfs3hp.cpp'
        if not source.exists():self.skipTest('Local verified Modern generation unavailable')
        rows=re.findall(r'registerMethod\(0x([0-9a-f]+), \{"<wsock32>([^" ]+)"',source.read_text())
        names='gethostname ntohs inet_addr gethostbyname ioctlsocket listen shutdown connect accept __WSAFDIsSet select send recv sendto WSAGetLastError getsockname bind htons inet_ntoa setsockopt recvfrom WSACleanup closesocket socket WSAStartup'.split()
        self.assertEqual([(int(p,16),n) for p,n in rows],[(0x400a83+i,n) for i,n in enumerate(names)])
        self.assertNotIn('<version>',source.read_text())

    def test_native_protocol_identity_is_not_pe_fileversion(self):
        folder=ROOT/'build/modern-glide3-game-generation-1080-v1'
        if not folder.exists():self.skipTest('Local verified Modern generation unavailable')
        consumer=(folder/'nfs3hp.27.cpp').read_text()
        self.assertIn('004a6ced  be98e85500',consumer)
        binary=ROOT/'local/resource-audit-egqtxajs/patch-files/nfs3.exe'
        if binary.exists():
            data=binary.read_bytes()
            self.assertEqual(data[0x15d298:0x15d2a0],b'27, 2.0\0')
            self.assertIn('2016.10.28.0301'.encode('utf-16le'),data)

if __name__=='__main__':unittest.main()
