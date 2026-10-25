"""Execute generated instruction fixtures using the real CPU/FPU/accessor types.

The MMX member alone is replaced in this host-only fixture (no MMX is tested).
No game assets or translated game routines are executed.
"""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / 'disasm')]
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from disasm.module import Module
from disasm.subroutine import Subroutine


class ModernInstructions(unittest.TestCase):
    def test_loop_destination_is_tracked(self):
        decoder=Cs(CS_ARCH_X86,CS_MODE_32);decoder.detail=True
        subroutine=Subroutine(None,None,b'',b'',[],False)
        instruction=next(decoder.disasm(bytes.fromhex('e2fe'),0x1000))
        subroutine.add_instruction(instruction)
        self.assertEqual(subroutine.static_labels,[(0x1000,0x1000)])

    def test_unsupported_instruction_is_fatal_and_identified(self):
        decoder = Cs(CS_ARCH_X86, CS_MODE_32)
        decoder.detail = True
        instruction = next(decoder.disasm(bytes.fromhex('c452f8'), 0x123456))
        instruction.precious_flags = True
        code = Module.generate(None,instruction,(0x123456,0x123459),{})
        with tempfile.TemporaryDirectory(prefix='nfs-unsupported-instruction-') as directory:
            cpp,binary=Path(directory)/'test.cpp',Path(directory)/'test'
            cpp.write_text('#include <x86.h>\nint main() {\n'+'\n'.join(code)+'\n}')
            subprocess.run([os.environ.get('CXX','clang++'),'-std=c++17','-I'+str(ROOT/'include'),str(cpp),'-o',str(binary)],check=True)
            result=subprocess.run([str(binary)],capture_output=True,text=True)
            self.assertNotEqual(result.returncode,0)
            self.assertIn('Unsupported guest instruction at 0x00123456: les',result.stderr)

    def test_generated_semantics(self):
        decoder = Cs(CS_ARCH_X86, CS_MODE_32)
        decoder.detail = True
        encodings = {
            'bt': '0fa308', 'bts': '0fab08', 'btr': '0fb308', 'btc': '0fbb08',
            'locked': 'f00fc10500010000', 'xadd': '0fc1c8', 'xaddAlias': '0fc100',
            'lodsw': '66ad', 'lodsd': 'ad', 'cmpsd': 'a7', 'repcmpsw': 'f366a7',
            'setae': '0f93c0', 'setl': '0f9cc0', 'setle': '0f9ec0',
            'fiadd': 'de000000', 'fimul': 'de08', 'fidiv': 'de30', 'fisubr': 'de28',
            'fist': 'df10', 'loop': 'e2fe',
        }
        functions = []
        for name, encoded in encodings.items():
            instruction = next(decoder.disasm(bytes.fromhex(encoded), 0x1000))
            instruction.precious_flags = True
            instruction.potential_destinations = []
            lines = Module.generate(None, instruction, (0x1000, 0x1010), {})
            if name == 'loop':
                lines = ['unsigned visits=0;', 'L_0x00001000: ++visits;'] + lines + ['return visits;']
            functions.append('%s %s(win32::WinApplication* app, x86::CPU& cpu) {\n%s\n}' % (
                'unsigned' if name == 'loop' else 'void', name, '\n'.join(lines)))
        accessor = (ROOT / 'include/lib/winapp.h').read_text()
        accessor = accessor[accessor.index('template< typename T >\nstruct MemoryAccessor'):accessor.index('template<>\nstruct MemoryAccessor<x86::IEEEf80>')]
        source = r'''
#include <cassert>
#include <cstdint>
#include <cstring>
#include <thread>
#define __EMSCRIPTEN__ 1
#define MMX_H_ 1
namespace x86 { struct MMX {}; }
#include <cpu.h>
namespace win32 {
class WinApplication;
ACCESSOR
class WinApplication {
 public:
 alignas(16) unsigned char memory[4096]{};
 template<class T> MemoryAccessor<T> getMemory(unsigned address) {
   assert(address + sizeof(T) <= sizeof(memory));
   return MemoryAccessor<T>{memory + address};
 }
};
}
FUNCTIONS
int main() {
 win32::WinApplication storage; auto* app=&storage; x86::CPU cpu{};
 cpu.init(0,0); cpu.eax=0x104; cpu.ecx=0xffffffff;
 app->getMemory<x86::reg32>(0x100)=0x80000000;
 bt(app,cpu); assert(cpu.flags.cf==1);
 btr(app,cpu); assert(cpu.flags.cf==1 && app->getMemory<x86::reg32>(0x100)==0);
 bts(app,cpu); assert(cpu.flags.cf==0 && app->getMemory<x86::reg32>(0x100)==0x80000000);
 btc(app,cpu); assert(cpu.flags.cf==1 && app->getMemory<x86::reg32>(0x100)==0);
 cpu.eax=0xffffffff; cpu.ecx=1; xadd(app,cpu);
 assert(cpu.eax==0 && cpu.ecx==0xffffffff && cpu.flags.cf && cpu.flags.zf && cpu.flags.af && cpu.flags.pf);
 cpu.eax=0x7fffffff; cpu.ecx=1; xadd(app,cpu); assert(cpu.flags.of && cpu.flags.sf && !cpu.flags.cf);
 cpu.eax=0x100; app->getMemory<x86::reg32>(0x100)=7; xaddAlias(app,cpu);
 assert(cpu.eax==7 && app->getMemory<x86::reg32>(0x100)==0x107);
 app->getMemory<x86::reg32>(0x100)=0;
 auto increment=[&] { x86::CPU cpu{}; for(unsigned i=0;i<10000;++i) {cpu.eax=1; locked(app,cpu);} };
 std::thread a(increment), b(increment); a.join(); b.join();
 assert(app->getMemory<x86::reg32>(0x100)==20000);
 cpu.esi=0x200; app->getMemory<x86::reg16>(0x200)=0x1234;
 lodsw(app,cpu); assert(cpu.ax==0x1234 && cpu.esi==0x202);
 cpu.flags.df=1; cpu.esi=0x200; app->getMemory<x86::reg32>(0x200)=0xabcdef01;
 lodsd(app,cpu); assert(cpu.eax==0xabcdef01 && cpu.esi==0x1fc);
 cpu.flags.df=0; cpu.esi=0x200; cpu.edi=0x300;
 app->getMemory<x86::reg32>(0x300)=0xabcdef01; cmpsd(app,cpu);
 assert(cpu.flags.zf && cpu.esi==0x204 && cpu.edi==0x304);
 cpu.esi=0x200; cpu.edi=0x300; cpu.ecx=4;
 app->getMemory<x86::reg16>(0x302)=0; repcmpsw(app,cpu);
 assert(!cpu.flags.zf && cpu.ecx==2 && cpu.esi==0x204 && cpu.edi==0x304);
 for(unsigned cf=0; cf<2; ++cf) for(unsigned sf=0;sf<2;++sf)
 for(unsigned of=0;of<2;++of) for(unsigned zf=0;zf<2;++zf) {
   cpu.flags.cf=cf;cpu.flags.sf=sf;cpu.flags.of=of;cpu.flags.zf=zf;
   setae(app,cpu); assert(cpu.al==!cf);
   setl(app,cpu); assert(cpu.al==(sf!=of));
   setle(app,cpu); assert(cpu.al==(zf || sf!=of));
 }
 cpu.ecx=3; cpu.flags.zf=1; assert(loop(app,cpu)==3 && cpu.flags.zf==1);
 cpu.eax=0x200; app->getMemory<x86::reg16>(0x200)=x86::reg16(-3);
 cpu.fpu.push(10.0); fiadd(app,cpu); assert(cpu.fpu.st(0)==7.0);
 fimul(app,cpu); assert(cpu.fpu.st(0)==-21.0);
 fidiv(app,cpu); assert(cpu.fpu.st(0)==7.0);
 fisubr(app,cpu); assert(cpu.fpu.st(0)==-10.0);
 for(unsigned mode=0;mode<4;++mode) {
   cpu.fpu.control.rc=mode; cpu.fpu.st(0)=-2.5; fist(app,cpu);
   int expected[]={-2,-3,-2,-2};
   assert(x86::sreg16(app->getMemory<x86::reg16>(0x200))==expected[mode]);
   assert(cpu.fpu.count==1);
 }
 cpu.fpu.st(0)=1e40; fist(app,cpu);
 assert(app->getMemory<x86::reg16>(0x200)==0x8000 && cpu.fpu.status.ie);
}
'''.replace('ACCESSOR', accessor).replace('FUNCTIONS', '\n'.join(functions))
        with tempfile.TemporaryDirectory(prefix='nfs-modern-instructions-') as directory:
            cpp, binary = Path(directory)/'test.cpp', Path(directory)/'test'
            cpp.write_text(source)
            subprocess.run([os.environ.get('CXX','clang++'), '-std=c++17', '-pthread', '-Wall', '-Wextra',
                            '-Werror', '-Wno-unused-parameter', '-I'+str(ROOT/'include'), str(cpp), '-o', str(binary)], check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    unittest.main()
