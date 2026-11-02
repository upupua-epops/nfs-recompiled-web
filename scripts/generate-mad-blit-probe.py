#!/usr/bin/env python3
"""Generate the pinned native MAD YUV-to-framebuffer path for isolated tests."""
import argparse,json,re,sys
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.dont_write_bytecode=True
sys.path[:0]=[str(ROOT),str(ROOT/'scripts'),str(ROOT/'disasm')]
from modern_inputs import LAYOUT,fingerprint,require_ignored_destination,verify_generation
from disasm import pefile
from disasm.module import Module
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
RANGES=[(0x4fd61c,0x4fd6ef),(0x4fd6ef,0x4fd7b6),(0x4fd7b6,0x4fd892),
        (0x4fd892,0x4fd8ee),(0x4fd8ee,0x4fd98c),(0x4fda20,0x4fdc82),(0x4fdc90,0x4fe1c9)]
def generate(exe,out,game=None):
    if fingerprint(exe)!=LAYOUT['binaries']['nfs3.exe']:raise ValueError('Unverified Modern executable')
    out=require_ignored_destination(out);pe=pefile.PE(str(exe));decoder=Cs(CS_ARCH_X86,CS_MODE_32);decoder.detail=True;emitter=Module.__new__(Module)
    lines=['// Generated native instructions, ignored test fixture, never game main.','#pragma once','#include <lib/winapp.h>',
           'namespace mad_fixture {','using win32::WinApplication;','struct Methods {']
    for start,_ in RANGES:lines.append(f'static void sub_{start:x}(WinApplication*,x86::CPU&);')
    lines+=['static void sub_4f90e0(WinApplication*,x86::CPU&) {NFS2_ASSERT(false);}', '};']
    count=0
    for start,end in RANGES:
        instructions=list(decoder.disasm(pe.get_data(start-0x400000,end-start),start))
        if sum(i.size for i in instructions)!=end-start:raise ValueError('Partial native instruction')
        labels={op.imm for i in instructions if i.mnemonic.startswith('j') for op in i.operands if op.type==2 and start<=op.imm<end}
        lines += [f'inline void Methods::sub_{start:x}(WinApplication* app,x86::CPU& cpu) {{','NFS2_USE(app);NFS2_USE(cpu);']
        for instruction in instructions:
            instruction.precious_flags=True;instruction.potential_destinations=[]
            if instruction.address in labels:lines.append(f'L_0x{instruction.address:08x}:')
            lines.append(f'// {instruction.address:x}: {instruction.mnemonic} {instruction.op_str}')
            lines+=emitter.generate(instruction,(start,end),{});count+=1
        lines+=['}']
    constants=pe.get_data(0x14e000,0x100)
    lines+=['inline void constants(WinApplication& app) {', 'const uint8_t bytes[]={'+','.join(str(b) for b in constants)+'};',
            'for(unsigned i=0;i<sizeof(bytes);++i)app.getMemory<uint8_t>(0x54e000+i)=bytes[i];','}','}']
    if game:
        verify_generation(game)
        bodies={}
        for path in game.glob('nfs3hp.*.cpp'):
            text=path.read_text()
            for start,_ in RANGES:
                found=re.search(r'void Application::sub_'+f'{start:x}'+r'\(WinApplication\* app, x86::CPU& cpu\)\n\{.*?\n\}',text,re.S)
                if found:bodies[start]=found[0].replace('void Application::','inline void Methods::',1)
        if len(bodies)!=len(RANGES):raise ValueError('Cannot extract compiled native translation')
        lines+=['namespace compiled_mad_fixture {','using win32::WinApplication;','struct Methods {']
        for start,_ in RANGES:lines.append(f'static void sub_{start:x}(WinApplication*,x86::CPU&);')
        lines+=['static void sub_4f90e0(WinApplication*,x86::CPU&) {NFS2_ASSERT(false);}', '};']
        lines+=[bodies[start] for start,_ in RANGES]+['}']
    out.mkdir(parents=True);(out/'native_mad_blit.h').write_text('\n'.join(lines)+'\n')
    (out/'evidence.json').write_text(json.dumps({'input':fingerprint(exe),'ranges':RANGES,'instructions':count,'limits':'Native YUV conversion only; 4f90e0 unrelated branch remains explicit fatal test boundary'},indent=2)+'\n')
    print('MAD-BLIT-FIXTURE:',count,'instructions');pe.close()
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--exe',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--game-generation',type=Path);a=p.parse_args();generate(a.exe,a.output,a.game_generation)
