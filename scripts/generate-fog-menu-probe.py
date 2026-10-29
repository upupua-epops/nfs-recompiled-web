#!/usr/bin/env python3
"""Generate actual native list count/left/right fragments, stopping before redraw/sound."""
import argparse
from pathlib import Path
import sys
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT),str(ROOT/'scripts'),str(ROOT/'disasm')]
from modern_inputs import verify_inputs,require_ignored_destination
from disasm import pefile
from disasm.module import Module
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--patch-directory',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
a=p.parse_args();out=require_ignored_destination(a.output);exe=verify_inputs(a.patch_directory,ROOT/'nfs3hp')['nfs3.exe'];pe=pefile.PE(str(exe))
try:
    cs=Cs(CS_ARCH_X86,CS_MODE_32);cs.detail=True;emitter=Module.__new__(Module)
    lines=['#include <lib/winapp.h>','namespace fog_navigation {','using win32::WinApplication;']
    for name,start,end in [('gate',0x431c1c,0x431c33),('count',0x442c62,0x442c6e),('left',0x464087,0x4640f2),('right',0x4640f6,0x464168)]:
        instructions=list(cs.disasm(pe.get_data(start-0x400000,end-start),start))
        if sum(i.size for i in instructions)!=end-start:raise ValueError('Partial native fragment')
        labels={op.imm for i in instructions if i.mnemonic.startswith('j') for op in i.operands if op.type==2 and start<=op.imm<end}
        lines += [f'inline void {name}(WinApplication* app,x86::CPU& cpu) {{','NFS2_USE(app);NFS2_USE(cpu);']
        for i in instructions:
            if i.address in labels:lines.append(f'L_0x{i.address:08x}:')
            lines.append(f'// {i.address:x}: {i.mnemonic} {i.op_str}');i.precious_flags=True
            if i.mnemonic=='jmp' and i.operands[0].imm==0x4642db:
                lines.append('return; // End of tested edit, before native redraw/sound.');continue
            if name=='count' and i.mnemonic=='je' and i.operands[0].imm==end:
                lines.append('if(cpu.flags.zf)return; // Native count loop exit.');continue
            lines+=emitter.generate(i,(start,end),{})
        lines+=['}']
    lines+=['}'];out.parent.mkdir(parents=True,exist_ok=True);out.write_text('\n'.join(lines)+'\n')
    print('FOG-NAV-FIXTURE-PASS: native count and wrapping edit fragments, no UI/game executed')
finally:pe.close()
