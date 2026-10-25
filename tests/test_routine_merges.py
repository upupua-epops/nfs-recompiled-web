"""A padding-split guest loop must remain local and use constant host stack."""
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from types import SimpleNamespace

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / 'disasm')]
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from disasm.module import Module, _reduce
from disasm.subroutine import Subroutine


class RoutineMerges(unittest.TestCase):
    def test_padding_split_backedge_executes_without_recursion(self):
        decoder = Cs(CS_ARCH_X86, CS_MODE_32)
        decoder.detail = True
        # JMP over patch padding, followed by LOOP back to the first fragment.
        owner = SimpleNamespace(read_section_data=lambda *args: b'')
        first = Subroutine(owner, None, b'', b'', [], False)
        second = Subroutine(owner, None, b'\x90' * 14, b'', [], False)
        for part, blob, address in [(first, 'eb0e', 0x1000),
                                    (second, 'e2eec3', 0x1010)]:
            for inst in decoder.disasm(bytes.fromhex(blob), address):
                part.add_instruction(inst)
        # Without the verified hint, the padding prevents automatic reduction.
        self.assertEqual(len(_reduce([first, second], [], [])), 2)
        old = Module.generate(None, second.instructions[0], (0x1010, 0x1013), {})
        self.assertIn('return sub_1000(app, cpu);', '\n'.join(old))
        merged, = _reduce([first, second], [], [(0x1000, 0x1010)])
        self.assertEqual(merged.instructions, first.instructions + second.instructions)
        bounds = (merged.get_start_address(), merged.get_end_address())
        code = []
        targets = {target for _, target in merged.static_labels}
        for inst in merged.instructions:
            if inst.address in targets:
                code.append('L_0x%08x: ++visits;' % inst.address)
            # RET is represented by the fixture's ordinary C++ return below;
            # this test isolates generated branches, not guest calling ABI.
            if inst.mnemonic != 'ret':
                code += Module.generate(None, inst, bounds, {})
        self.assertNotIn('return sub_', '\n'.join(code))
        source = '''#include <cassert>
struct CPU { unsigned ecx=100000, esp=0x1234; };
unsigned run(CPU& cpu) {
 unsigned visits=0;
 CODE
 return visits;
}
int main() { CPU cpu; assert(run(cpu)==200000); assert(cpu.esp==0x1234); }
'''.replace('CODE', '\n'.join(code))
        with tempfile.TemporaryDirectory(prefix='nfs-routine-merge-') as directory:
            cpp, binary = Path(directory)/'test.cpp', Path(directory)/'test'
            cpp.write_text(source)
            subprocess.run([os.environ.get('CXX', 'clang++'), '-std=c++17', '-O0',
                            '-Wall', '-Wextra', '-Werror', str(cpp), '-o', str(binary)], check=True)
            subprocess.run([str(binary)], check=True)


if __name__ == '__main__':
    unittest.main()
