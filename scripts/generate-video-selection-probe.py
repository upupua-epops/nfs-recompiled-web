#!/usr/bin/env python3
"""Translate isolated pinned menu routines for a synthetic-memory unit probe.

No game startup, rendering, audio, filesystem, timers or race routines are run.
Generated translated instructions stay ignored, like the full translation.
"""
import argparse
from pathlib import Path
import struct
import sys

sys.dont_write_bytecode=True
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT),str(ROOT/'disasm'),str(ROOT/'scripts')]
from modern_inputs import require_ignored_destination,verify_inputs
from disasm import pefile
from disasm.module import Module
from disasm.dll import web_video_read
from capstone import Cs,CS_ARCH_X86,CS_MODE_32

POINTS=(0x448342,0x4483ee,0x448508,0x448524,0x44854f)


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--patch-directory',type=Path,required=True)
    parser.add_argument('--dll-directory',type=Path,default=ROOT/'nfs3hp')
    parser.add_argument('--output',type=Path,required=True)
    parser.add_argument('--menu-only',action='store_true',help='Game menu fragments only; use the actual Modern Glide3 DLL for enumeration and opening')
    args=parser.parse_args();out=require_ignored_destination(args.output)
    paths=verify_inputs(args.patch_directory,args.dll_directory)
    image=pefile.PE(str(paths['nfs3.exe']));driver=pefile.PE(str(paths['voodoo2a.dll']))
    try:
        decoder=Cs(CS_ARCH_X86,CS_MODE_32);decoder.detail=True
        emitter=Module.__new__(Module)
        ranges=[(0x448210,0x44831e),(0x448320,0x448345),(0x448348,0x448368),
                (0x448374,0x44837c),(0x44837c,0x448392),(0x448394,0x4483fd),(0x448400,0x448425),
                (0x4484bc,0x448553),(0x4bed90,0x4bedca),(0x4bedcc,0x4bee5e),
                (0x4bee60,0x4beea3),(0x4beea4,0x4beeb0)]
        stubs=[0x485680,0x4df690,0x43778c]
        lines=['// Generated isolated unit fixture, never game startup.',
               '#include <lib/winapp.h>','#include <web_video_modes.h>','#include <array>',
               'namespace video_fixture {','using win32::WinApplication;',
               'inline bool adapted=false,cancel=false;','inline unsigned hudRebuilds=0;',
               'struct Row {unsigned width,height,bits,flags,color,aux,glide;};',
               'inline constexpr std::array<Row,%u> rows{{'%(0 if args.menu_only else 16)]
        for index in (() if args.menu_only else range(1,17)):
            words=struct.unpack('<10I',driver.get_data(0xfe18+index*40,40))
            enum,=struct.unpack('<I',driver.get_data(0x100e8+index*4,4))
            lines.append('    {%s},'%','.join(str(n) for n in [*words[:3],*words[4:7],enum]))
        lines+=['}};','struct Methods {']
        for address in [start for start,_ in ranges]+stubs:
            lines.append(f'    static void sub_{address:x}(WinApplication* app,x86::CPU& cpu);')
        lines+=['};']
        for start,end in ranges:
            instructions=list(decoder.disasm(image.get_data(start-0x400000,end-start),start))
            if sum(i.size for i in instructions)!=end-start:raise ValueError('Partial instruction range')
            labels={op.imm for i in instructions if i.mnemonic.startswith('j') or i.mnemonic.startswith('loop')
                    for op in i.operands if op.type==2 and start<=op.imm<end}
            lines += [f'inline void Methods::sub_{start:x}(WinApplication* app,x86::CPU& cpu) {{','    NFS2_USE(app);NFS2_USE(cpu);']
            for instruction in instructions:
                instruction.precious_flags=True
                if instruction.address in labels:lines.append(f'L_0x{instruction.address:08x}:')
                if instruction.address in POINTS:
                    lines.append(f'    if (adapted) nfs3hp::videoMenuEvent(*app,cpu,0x{instruction.address:x});')
                lines.append(f'    // {instruction.address:x}: {instruction.mnemonic} {instruction.op_str}')
                lines+=['    '+line for line in emitter.generate(instruction,(start,end),{})]
            lines+=['}']
        driver.relocate_image(0xaa3200)
        reads={0xaa51c9:0xab3030,0xaa5200:0xab32e8,0xaa5239:0xab3018,0xaa5240:0xab301c,0xaa5338:0xab32e8}
        lines+=['struct DriverReads {']
        for pc,base in (() if args.menu_only else reads.items()):
            instruction=next(decoder.disasm(driver.get_data(pc-0xaa3200,16),pc))
            instruction.precious_flags=True
            code=web_video_read(instruction,emitter.generate(instruction,(pc,pc+instruction.size),{}),base)
            lines += [f'static void read_{pc:x}(WinApplication* app,x86::CPU& cpu) {{']+code+['}']
        lines+=['};','inline void Methods::sub_485680(WinApplication*,x86::CPU& cpu) {++hudRebuilds;cpu.esp+=4;}',
                'inline void Methods::sub_43778c(WinApplication*,x86::CPU& cpu) {cpu.eax=cancel;cpu.esp+=4;}',
                'inline void Methods::sub_4df690(WinApplication*,x86::CPU& cpu) {cpu.eax=0;cpu.esp+=4;}',
                '}']
        out.parent.mkdir(parents=True,exist_ok=True);out.write_text('\n'.join(lines)+'\n')
        print('Generated isolated selection fixture:',len(ranges),'routines; UI/string/HUD services stubbed; no game execution')
    finally:image.close();driver.close()


if __name__=='__main__':main()
