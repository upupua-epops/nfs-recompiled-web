#!/usr/bin/env python3
"""Translate the real config loader decision; file I/O/default services are doubles."""
import argparse
from pathlib import Path
import sys
sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / 'scripts'), str(ROOT / 'disasm')]
from modern_inputs import verify_inputs, require_ignored_destination
from disasm import pefile
from disasm.module import Module
from capstone import Cs, CS_ARCH_X86, CS_MODE_32


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--patch-directory', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    a = p.parse_args()
    paths = verify_inputs(a.patch_directory, ROOT / 'nfs3hp')
    out = require_ignored_destination(a.output)
    image = pefile.PE(str(paths['nfs3.exe']))
    try:
        decoder = Cs(CS_ARCH_X86, CS_MODE_32); decoder.detail = True
        emitter = Module.__new__(Module)
        start, end = 0x472aac, 0x472aeb
        ins = list(decoder.disasm(image.get_data(start - 0x400000, end-start), start))
        assert sum(i.size for i in ins) == end-start
        targets = {op.imm for i in ins if i.mnemonic.startswith('j') for op in i.operands if op.type == 2}
        calls = {op.imm for i in ins if i.mnemonic == 'call' for op in i.operands if op.type == 2}
        assert calls == {0x472230, 0x472404, 0x4723f0, 0x472d10, 0x485880, 0x472298, 0x472248}
        lines = ['// Pinned native loader tail; explicit service doubles in the test.',
                 'namespace defaults_fixture {', 'struct Methods {']
        for pc in sorted(calls):
            lines.append(f'static void sub_{pc:x}(win32::WinApplication*,x86::CPU&);')
        lines += ['static void load(win32::WinApplication* app,x86::CPU& cpu) {']
        for i in ins:
            i.precious_flags = True
            if i.address in targets: lines.append(f'L_0x{i.address:08x}:')
            if i.address == 0x472adc:
                lines.append('nfs3hp::applyGlide3GraphicsDefaults(*app);')
            lines.append(f'// {i.address:x} {i.bytes.hex()} {i.mnemonic} {i.op_str}')
            # The original jump to the common continuation is the fixture exit.
            lines.extend(emitter.generate(i, (start,end+1), {}))
        lines += ['L_0x00472aeb: return;', '}', '};', '}']
        out.parent.mkdir(parents=True, exist_ok=True)
        out.write_text('\n'.join(lines)+'\n')
        print('Generated native loader decision fixture:', out)
    finally: image.close()


if __name__ == '__main__': main()
