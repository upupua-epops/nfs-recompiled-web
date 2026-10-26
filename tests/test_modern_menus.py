"""Exercise padded callback registration; optionally verify the pinned local PE.

Synthetic code is sufficient for the generator regression. Game bytes are never
embedded in this test or written to version-controlled files.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / 'disasm'), str(ROOT / 'scripts')]
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from disasm.application import Application
from disasm.subroutine import Subroutine
from modern_inputs import LAYOUT, fingerprint


class MenuCallbacks(unittest.TestCase):
    def test_callback_entry_after_padding_is_registered_and_executed(self):
        decoder = Cs(CS_ARCH_X86, CS_MODE_32)
        decoder.detail = True
        blob = bytes.fromhex('909040c3')  # Two padding bytes, INC EAX, RET.
        app = Application.__new__(Application)
        app.application_name = 'fixture'
        app.sections = [(blob, 0x401000, len(blob), b'_code', True, True)]
        app.entry_point = 0x401002
        app.dll_imports = []
        app.read_section_data = lambda section, start, end: blob[start-0x401000:end-0x401000]
        routine = Subroutine(app, 0, b'', b'', [], False)
        routine.instructions = list(decoder.disasm(blob, 0x401000))
        for instruction in routine.instructions:
            instruction.precious_flags = False
        app.subroutines = [routine.duplicate_split(0x401002)]
        with tempfile.TemporaryDirectory(prefix='nfs-menu-callback-') as directory:
            before = Path.cwd()
            try:
                os.chdir(directory)
                app.write()
            finally:
                os.chdir(before)
            directory = Path(directory)
            (directory/'lib').mkdir()
            for name in ['wrapper.h', 'webstacktrace.h', 'thread.h', 'memmap.h']:
                target = directory/('winapi' if name == 'wrapper.h' else 'lib')/name
                target.parent.mkdir(exist_ok=True)
                target.write_text('')
            (directory/'x86.h').write_text('''#pragma once
#define NFS2_USE(x) (void)x
namespace x86 { using reg8=unsigned char; struct CPU {unsigned eax=0,esp=100;}; }
''')
            (directory/'lib/winapp.h').write_text('''#pragma once
#include <x86.h>
#include <cassert>
#include <initializer_list>
#include <map>
namespace win32 {
class WinApplication;
struct Method {const char* name;void(*fn)(WinApplication*,x86::CPU&);};
struct Section {const x86::reg8* data;unsigned address,size;};
class WinApplication {public:
 x86::CPU m_cpu;std::map<unsigned,Method> methods;
 WinApplication(const char*,unsigned,std::initializer_list<Section>) {}
 void registerMethod(unsigned a,Method m) {methods[a]=m;}
 void runThread(x86::CPU& c,unsigned a) {
  assert(a==0x401002 && methods.count(a));methods.at(a).fn(this,c);
  assert(c.eax==1 && c.esp==104);
 }
};
}
''')
            (directory/'main.cpp').write_text('#include "fixture.h"\nint main(){fixture::Application app("test");app.execute();}\n')
            generated = directory/'src/fixture/disassembly'
            sources = [str(p) for p in generated.glob('*.cpp')]
            binary = directory/'test'
            subprocess.run([os.environ.get('CXX', 'clang++'), '-std=c++17', '-Wall', '-Wextra', '-Werror',
                '-I'+str(directory), '-I'+str(generated), *sources, str(directory/'main.cpp'), '-o', str(binary)], check=True)
            subprocess.run([str(binary)], check=True)

    @unittest.skipUnless((ROOT/'local/web-data-modern/nfs3.exe').exists(), 'Pinned local PE unavailable')
    def test_audio_callback_consumers_match_pinned_pe(self):
        from disasm import pefile
        path = ROOT/'local/web-data-modern/nfs3.exe'
        self.assertEqual(fingerprint(path), LAYOUT['binaries']['nfs3.exe'])
        pe = pefile.PE(str(path))
        decoder = Cs(CS_ARCH_X86, CS_MODE_32)
        decoder.detail = True
        for site, offset, target in [(0x43772b, 0x2c, 0x437758), (0x437732, 0x78, 0x437740)]:
            instruction = next(decoder.disasm(pe.get_data(site-0x400000, 16), site))
            self.assertEqual(instruction.mnemonic, 'mov')
            self.assertEqual(instruction.operands[0].mem.disp, offset)
            self.assertEqual(instruction.operands[1].imm, target)
            self.assertIn(hex(target), LAYOUT['callbacks'])
        # Save point is reached only after the accepted Single Race name copy.
        self.assertEqual(pe.get_data(0x44aff8-0x400000, 5), bytes.fromhex('be05000000'))
        self.assertEqual(pe.get_data(0x438208-0x400000, 5), bytes.fromhex('bbffffffff'))
        callback = next(decoder.disasm(pe.get_data(0x45cf2d-0x400000, 5), 0x45cf2d))
        self.assertEqual(callback.mnemonic, 'push')
        self.assertEqual(callback.operands[0].imm, 0x45cdd0)
        self.assertIn('0x45cdd0', LAYOUT['callbacks'])


if __name__ == '__main__':
    unittest.main()
