#!/usr/bin/env python3
"""Generate two pinned native graphics-only routines for isolated CPU tests.

No startup, game loop, physics, AI, renderer or resource loading is run. Original
instruction/data bytes remain in a new ignored fixture, never in Git.
"""
import argparse
from pathlib import Path
import sys

sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT),str(ROOT/'disasm'),str(ROOT/'scripts')]
from modern_inputs import verify_inputs,require_ignored_destination
from disasm import pefile
from disasm.module import Module
from disasm.visibility import verify_points
from capstone import Cs,CS_ARCH_X86,CS_MODE_32


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--patch-directory',type=Path,required=True)
    p.add_argument('--dll-directory',type=Path,default=ROOT/'nfs3hp')
    p.add_argument('--output',type=Path,required=True)
    a=p.parse_args();out=require_ignored_destination(a.output)
    paths=verify_inputs(a.patch_directory,a.dll_directory);image=pefile.PE(str(paths['nfs3.exe']))
    try:
        decoder=Cs(CS_ARCH_X86,CS_MODE_32);decoder.detail=True
        verify_points(image,decoder);emitter=Module.__new__(Module)
        lines=['#include <lib/winapp.h>','namespace visibility_fixture {','using win32::WinApplication;']
        for name,pc,count in [('ranges',0x41d6e4,256),('scale',0x536ce4,8)]:
            lines.append('inline const unsigned char '+name+'[]={'+','.join(map(str,image.get_data(pc-0x400000,count)))+'};')
        lines+=['struct Methods {','static void sub_41aa60(WinApplication*,x86::CPU&);',
                'static void sub_41d620(WinApplication*,x86::CPU&);','};']
        for start,end in [(0x41aa60,0x41aa97),(0x41d620,0x41d6e4)]:
            instructions=list(decoder.disasm(image.get_data(start-0x400000,end-start),start))
            if sum(i.size for i in instructions)!=end-start:raise ValueError('Partial native routine')
            labels={op.imm for i in instructions if i.mnemonic.startswith('j') or i.mnemonic.startswith('loop')
                for op in i.operands if op.type==2 and start<=op.imm<end}
            lines+=[f'inline void Methods::sub_{start:x}(WinApplication* app,x86::CPU& cpu) {{','NFS2_USE(app);NFS2_USE(cpu);']
            for ins in instructions:
                ins.precious_flags=True
                if ins.address in labels:lines.append(f'L_0x{ins.address:08x}:')
                lines.append(f'// {ins.address:x}: {ins.mnemonic} {ins.op_str}')
                lines+=emitter.generate(ins,(start,end),{})
            lines+=['}']
        lines+=['}'];out.parent.mkdir(parents=True,exist_ok=True);out.write_text('\n'.join(lines)+'\n')
        print('VISIBILITY-FIXTURE-PASS: native range setup and LOD only; no game execution')
    finally:image.close()


if __name__=='__main__':main()
