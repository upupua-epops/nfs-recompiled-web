"""Compile and execute a small generated mixed-table fixture, never game code."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
sys.path.insert(0, str(ROOT / 'disasm'))
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from disasm.codegen.arguments import get_goto_address
from disasm.module import Module


class MixedJumps(unittest.TestCase):
    def fixture(self, targets):
        instruction = next(Cs(CS_ARCH_X86, CS_MODE_32).disasm(bytes.fromhex('ff248500600000'), 0x1000))
        # Capstone detail is needed for the actual decoded addressing mode.
        decoder = Cs(CS_ARCH_X86, CS_MODE_32)
        decoder.detail = True
        instruction = next(decoder.disasm(instruction.bytes, 0x1000))
        instruction.potential_destinations = targets
        subroutine = SimpleNamespace(instructions=[SimpleNamespace(address=x) for x in (0x1000, 0x1007, 0x1010)],
            dynamic_labels=[(0x1000, x) for x in targets],
            get_start_address=lambda: 0x1000, get_end_address=lambda: 0x1020)
        owner = SimpleNamespace(subroutines=[SimpleNamespace(get_entry_point=lambda x=x: x)
                                              for x in (0x1000, 0x1020, 0x2000)])
        branch = get_goto_address(instruction, (0x1000, 0x1020), {}, instruction.operands[0])
        tails = '\n'.join(Module.dynamic_jump_cases(owner, subroutine))
        return branch, tails

    def test_mixed_table_executes_local_and_external_paths(self):
        branch, tails = self.fixture([0x1007, 0x1010, 0x2000, 0x1020])
        text = '''#include <cassert>
#include <cstdint>
#include <cstdlib>
namespace x86 { using reg32 = uint32_t; }
struct CPU { unsigned eax=0, ip=0, esp=0x1234, result=0; };
struct App {
  unsigned target=0;
  template<class T> T getMemory(unsigned) { return target; }
  void dynamic_call(unsigned ip, CPU& c) { assert(c.esp==0x1234); c.result=ip; }
};
void run(App* app, CPU& cpu) {
  goto start;
dynamic_jump:
  switch(cpu.ip) {
start:
  BRANCH
  case 0x1007: cpu.result=7; return;
  case 0x1010: cpu.result=16; return;
  TAILS
  default: std::abort();
  }
}
int main(int argc, char**) {
  CPU c; App a;
  if(argc>1) { a.target=0x9999; run(&a,c); return 99; }
  for(unsigned t: {0x1007u,0x1010u,0x2000u,0x1020u}) {
    a.target=t; run(&a,c); assert(c.result==(t==0x1007?7:t==0x1010?16:t));
  }
}
'''.replace('BRANCH', branch).replace('TAILS', tails).replace('#include <cassert>', '#include <cassert>\n#include <initializer_list>')
        with tempfile.TemporaryDirectory(prefix='nfs-indirect-jumps-') as directory:
            source, binary = Path(directory)/'test.cpp', Path(directory)/'test'
            source.write_text(text)
            subprocess.run([os.environ.get('CXX', 'clang++'), '-std=c++17', '-Wall', '-Wextra', '-Werror',
                            str(source), '-o', str(binary)], check=True)
            subprocess.run([str(binary)], check=True)
            self.assertNotEqual(subprocess.run([str(binary), 'invalid'], capture_output=True).returncode, 0)

    def test_external_only_table_still_references_switch(self):
        branch, tails = self.fixture([0x2000, 0x1020])
        self.assertIn('goto dynamic_jump', branch)
        self.assertIn('case 0x00001020', tails)  # End address is exclusive.

    def test_unknown_external_target_is_rejected(self):
        with self.assertRaisesRegex(ValueError, 'Unregistered'):
            self.fixture([0x3000])

    def test_mid_instruction_target_is_rejected(self):
        with self.assertRaisesRegex(ValueError, 'instruction boundary'):
            self.fixture([0x1008])


if __name__ == '__main__':
    unittest.main()
