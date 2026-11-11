#!/usr/bin/env python3
"""Pinned original HOST outcome branches; synthetic frame/critical fixtures only."""
import argparse
from pathlib import Path
import sys
sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT),str(ROOT/'scripts'),str(ROOT/'disasm')]
from modern_inputs import fingerprint,LAYOUT,require_ignored_destination
from disasm import pefile
from disasm.module import Module
from capstone import Cs,CS_ARCH_X86,CS_MODE_32

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--binary',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    a=p.parse_args();assert fingerprint(a.binary)==LAYOUT['binaries']['nfs3.exe']
    output=require_ignored_destination(a.output);pe=pefile.PE(str(a.binary))
    decoder=Cs(CS_ARCH_X86,CS_MODE_32);decoder.detail=True;emitter=Module.__new__(Module)
    lines=['#include <lib/winapp.h>','#include "barrier_admission.h"','namespace outcome_fixture {']
    try:
        for name,start,end in [('tail',0x4a6b4b,0x4a6b74),('deadline',0x4a6b04,0x4a6b25),('inactive',0x4a6ae6,0x4a6b04)]:
            ins=list(decoder.disasm(pe.get_data(start-0x400000,end-start),start))
            assert sum(i.size for i in ins)==end-start
            targets={o.imm for i in ins if i.mnemonic.startswith('j') for o in i.operands if o.type==2}
            lines.append(f'inline void {name}(win32::WinApplication* app,x86::CPU& cpu) {{')
            for i in ins:
                i.precious_flags=True
                if i.address in targets:lines.append(f'L_0x{i.address:08x}:')
                if i.address in [0x4a6b60,0x4a6b67,0x4a6b13,0x4a6af9]:
                    lines.append(f'net1::barrierCheckpoint(app,cpu,0x{i.address:x});')
                lines.append(f'// {i.address:08x} {i.bytes.hex()} {i.mnemonic} {i.op_str}')
                lines.extend(emitter.generate(i,(min(start,*targets),max(end,*targets)+1),{}))
            for target in sorted(targets):
                if not start<=target<end:lines.append(f'L_0x{target:08x}:')
            lines.append('return; }')
        lines.append('}');output.parent.mkdir(parents=True,exist_ok=True);output.write_text('\n'.join(lines)+'\n')
    finally:pe.close()
if __name__=='__main__':main()
