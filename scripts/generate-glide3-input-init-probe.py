#!/usr/bin/env python3
"""Translate only the pinned DirectInput initialization/reentry path. Never game main."""
import argparse
import json
from pathlib import Path
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.dont_write_bytecode=True
sys.path[:0]=[str(ROOT),str(ROOT/'disasm'),str(ROOT/'scripts')]
from modern_inputs import LAYOUT, fingerprint, require_ignored_destination
from disasm import pefile
from disasm.module import Module
from capstone import Cs,CS_ARCH_X86,CS_MODE_32

def generate(exe,out):
    if fingerprint(exe)!=LAYOUT['binaries']['nfs3.exe']:raise ValueError('Unverified Modern executable')
    out=require_ignored_destination(out)
    image=pefile.PE(str(exe));decoder=Cs(CS_ARCH_X86,CS_MODE_32);decoder.detail=True
    emitter=Module.__new__(Module)
    # Full initializer, real import tail thunk, and acquisition prefix. The
    # continuation at 4350c8 is an explicit observer boundary, NOT implemented
    # mouse setup. The test never claims execution beyond this boundary.
    ranges=[(0x434f20,0x434fc2),(0x4350a0,0x4350c8),(0x533ee0,0x533ee6)]
    lines=['// Generated from hash-verified Modern bytes; isolated technical fixture.',
           '#pragma once','#include <lib/winapp.h>','#include <cstring>',
           'namespace input_fixture {','using win32::WinApplication;',
           'void observe(WinApplication*,x86::CPU&,uint32_t);','struct Methods {']
    for address in [start for start,_ in ranges]+[0x4e070c,0x4350c8,0x435220]:
        lines.append(f'static void sub_{address:x}(WinApplication*,x86::CPU&);')
    lines+=['};']
    records=[]
    for start,end in ranges:
        instructions=list(decoder.disasm(image.get_data(start-0x400000,end-start),start))
        if sum(i.size for i in instructions)!=end-start:raise ValueError('Partial instruction range')
        labels={op.imm for i in instructions if i.mnemonic.startswith('j')
                for op in i.operands if op.type==2 and start<=op.imm<end}
        lines += [f'inline void Methods::sub_{start:x}(WinApplication* app,x86::CPU& cpu) {{','NFS2_USE(app);NFS2_USE(cpu);']
        if start in (0x434f20,0x4350a0):lines += [f'observe(app,cpu,0x{start:x});if(cpu.terminate)return;']
        for instruction in instructions:
            instruction.precious_flags=True
            instruction.potential_destinations=[]
            if instruction.address in labels:lines.append(f'L_0x{instruction.address:08x}:')
            lines.append(f'// {instruction.address:x}: {instruction.mnemonic} {instruction.op_str}')
            lines+=emitter.generate(instruction,(start,end),{})
            records.append({'pc':hex(instruction.address),'bytes':bytes(instruction.bytes).hex(),
                            'instruction':instruction.mnemonic+' '+instruction.op_str})
        lines+=['}']
    lines += [
        '// Memory clearing helper is a declared test double, not another translated routine.',
        'inline void Methods::sub_4e070c(WinApplication* app,x86::CPU& cpu) {std::memset(&app->getMemory<char>(cpu.eax),0,cpu.edx);cpu.esp+=4;}',
        '// Resume at the real common epilogue; no mouse initialization is simulated.',
        'inline void Methods::sub_4350c8(WinApplication* app,x86::CPU& cpu) {observe(app,cpu,0x4350c8);sub_435220(app,cpu);}',
        'inline void Methods::sub_435220(WinApplication* app,x86::CPU& cpu) {',
        'cpu.esp=cpu.ebp;cpu.ebp=app->getMemory<uint32_t>(cpu.esp);cpu.esp+=4;',
        'cpu.esi=app->getMemory<uint32_t>(cpu.esp);cpu.esp+=4;cpu.edx=app->getMemory<uint32_t>(cpu.esp);cpu.esp+=4;',
        'cpu.ecx=app->getMemory<uint32_t>(cpu.esp);cpu.esp+=4;cpu.ebx=app->getMemory<uint32_t>(cpu.esp);cpu.esp+=8;}',
        '}']
    image.close();out.mkdir(parents=True)
    (out/'native_input_init.h').write_text('\n'.join(lines)+'\n')
    (out/'evidence.json').write_text(json.dumps({'input':fingerprint(exe),'ranges':ranges,'instructions':records,
        'limits':'Real initialization, real import thunk, acquisition prefix only; memory-clear test double and explicit pre-mouse observer boundary'},indent=2)+'\n')
    print('INPUT-INIT-FIXTURE:',len(records),'verified instructions; no game startup')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    args=p.parse_args();generate(args.exe,args.output)
