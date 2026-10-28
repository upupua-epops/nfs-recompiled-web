#!/usr/bin/env python3
"""Pinned PE evidence and a mathematical model; never execute translated game code."""
import argparse
import json
import math
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]


def full_centered_projection(width, height, horizontal=None):
    """Model the inspected Full/Centered, single-view route, not all cameras.

    sub_4be5e0 builds a 4:3 virtual rectangle and a separate physical clip.
    sub_4dbc48 sets Auto horizontal FOV; sub_4dbcc0 derives virtual vertical FOV;
    sub_4bf260 supplies focal scales used by projected vertices. Use mathematical
    degrees here, not an emulation/claim of x87 bit-exact rounding.
    """
    if width <= 0 or height <= 0:
        raise ValueError('Positive dimensions required')
    aspect = width / height
    automatic = max(90., min(107., math.degrees(2 * math.atan(aspect * .75))))
    angle = automatic if horizontal is None else horizontal
    if not 0 < angle < 180:
        raise ValueError('Unsupported mathematical angle')
    virtual_height = width * 3 // 4
    virtual_y = (height - virtual_height) // 2
    half_h = math.radians(angle / 2)
    half_v = math.atan(.75 * math.tan(half_h))
    fx = width / (2 * math.tan(half_h))
    fy = virtual_height / (2 * math.tan(half_v))
    return dict(width=width, height=height, aspect=aspect,
                autoHorizontalDegrees=automatic, selectedHorizontalDegrees=angle,
                virtual=[0, virtual_y, width, virtual_height], clip=[0, 0, width, height],
                center=[width/2, virtual_y+virtual_height/2], focal=[fx, fy],
                visibleVerticalDegrees=math.degrees(2 * math.atan(height / (2 * fy))),
                normalizedHudXScale=(4/3)/aspect,
                uiRect=[(width-height*4//3)//2, 0, height*4//3, height])


def inspect(patch_directory, generated, dll_directory):
    sys.path[:0] = [str(ROOT), str(ROOT/'disasm'), str(ROOT/'scripts')]
    from modern_inputs import verify_inputs, verify_generation
    from disasm import pefile
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    info = verify_generation(generated)
    paths = verify_inputs(patch_directory, dll_directory)
    image = pefile.PE(str(paths['nfs3.exe']))
    driver = pefile.PE(str(paths['voodoo2a.dll']))
    try:
        decoder = Cs(CS_ARCH_X86, CS_MODE_32)
        # Known entry/instruction boundaries, exact lengths ending before padding.
        ranges = [(0x4dbc48,0x49),(0x4dbc94,0x2a),(0x4dbcc0,0x75),
                  (0x4be570,0x61),(0x4be5e0,0x27a),(0x485680,0xdb),
                  (0x4becd0,0x45),(0x4bed20,0x2e),(0x4bed50,0x19),
                  (0x4bf260,0x110),(0x4bf1b0,0xa1),(0x4bf420,0x8c)]
        blocks = {}
        instructions = {}
        for start,size in ranges:
            decoded = list(decoder.disasm(image.get_data(start-0x400000,size),start))
            if sum(i.size for i in decoded)!=size:
                raise ValueError(f'Incomplete instruction range: {start:x}')
            rows = [dict(address=hex(i.address), instruction=i.mnemonic+' '+i.op_str) for i in decoded]
            blocks[hex(start)] = rows
            instructions.update({i.address:i.mnemonic+' '+i.op_str for i in decoded})
        checks = {0x4dbc48:'fild dword ptr [0x6fd1e4]',
                  0x4dbc56:'fmul dword ptr [0x5401cc]',
                  0x4dbc8a:'fstp dword ptr [0x55fecc]',
                  0x4be60d:'imul eax, eax, 3',0x4be610:'sar eax, 2',
                  0x4be748:'call 0x4dbc48',0x4dbd2a:'call 0x4bf260',
                  0x4bf350:'fstp dword ptr [0x56009c]',
                  0x4bf356:'fstp dword ptr [0x5600a0]',
                  0x4bf1e8:'mov dword ptr [0x7d34fc], eax',
                  0x4bf1f0:'mov dword ptr [0x7d350c], eax',
                  0x4bf469:'mov ecx, dword ptr [0x7d34fc]',
                  0x4bf46f:'mov edx, dword ptr [0x7d350c]'}
        checks.update({0x4856b5:'fild dword ptr [0x6fd1e8]',
                       0x4856c1:'fdivr dword ptr [0x53f420]',
                       0x4856d3:'fdivr dword ptr [0x53f424]',
                       0x485718:'fld dword ptr [edi + 0xc]',
                       0x485724:'fidiv dword ptr [0x53f428]'})
        for address,expected in checks.items():
            if instructions.get(address) != expected:
                raise ValueError(f'PE semantic boundary differs: {address:x}')
        constants = {}
        for address,expected in [(0x5401c0,.5),(0x5401cc,.75),(0x5401d0,90.),(0x5401d4,107.),(0x53f420,.75)]:
            value, = struct.unpack('<f',image.get_data(address-0x400000,4))
            if value != expected: raise ValueError('Unexpected projection constant')
            constants[hex(address)] = value
        driver.relocate_image(int(info['dllBases'][2],0))
        rows = []
        for index in range(1,17):
            words = struct.unpack('<10I',driver.get_data(0xfe18+index*40,40))
            code, = struct.unpack('<I',driver.get_data(0x100e8+index*4,4))
            if words[:3] == (856,480,16): rows.append(dict(index=index,glideCode=code))
        if len(rows)!=1 or rows[0]['glideCode']!=0x0a:
            raise ValueError('Native 856x480 driver mapping differs')
        return dict(inputs=info['inputs'],constants=constants,blocks=blocks,native856=rows,
                    models=[full_centered_projection(w,h) for w,h in [(640,480),(800,600),(856,480),(1280,720)]],
                    caveat='Static PE plus mathematical Full/Centered Auto model; not runtime, all-camera, culling-scene or visual validation.')
    finally:
        image.close();driver.close()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--patch-directory',type=Path,required=True)
    parser.add_argument('--generated',type=Path,required=True)
    parser.add_argument('--dll-directory',type=Path,default=ROOT/'nfs3hp')
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();output=args.output.resolve()
    if output.exists() or not any(output.is_relative_to(ROOT/name) for name in ['local','build']):
        parser.error('Choose a new report under local/ or build/')
    report=inspect(args.patch_directory,args.generated,args.dll_directory)
    output.parent.mkdir(parents=True,exist_ok=True)
    output.write_text(json.dumps(report,indent=2)+'\n')
    print('WIDESCREEN-EVIDENCE-PASS: pinned projection/HUD/clip boundaries, constants and native 856 mode; no game execution')


if __name__=='__main__':
    main()
