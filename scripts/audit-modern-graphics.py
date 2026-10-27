#!/usr/bin/env python3
"""Read pinned Modern graphics metadata; never run or modify the PE/DLL inputs.

Output stays ignored. Runtime acceptance and visible effects require separate
Safari observations; a driver table or a menu binding is not dynamic validation.
"""
import argparse
import json
from pathlib import Path
import struct
import sys

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT), str(ROOT / 'disasm'), str(ROOT / 'scripts')]
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from disasm import pefile
from modern_inputs import verify_generation, verify_inputs


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--generated', type=Path, required=True)
    parser.add_argument('--patch-directory', type=Path, required=True)
    parser.add_argument('--dll-directory', type=Path, default=ROOT / 'nfs3hp')
    parser.add_argument('--output', type=Path, required=True)
    args = parser.parse_args()
    output = args.output.resolve()
    if output.exists() or not any(output.is_relative_to(ROOT / name) for name in ['local', 'build']):
        parser.error('Choose a NEW report under local/ or build/')
    info = verify_generation(args.generated)
    paths = verify_inputs(args.patch_directory, args.dll_directory)
    exe = pefile.PE(str(paths['nfs3.exe']))
    driver = pefile.PE(str(paths['voodoo2a.dll']))
    try:
        base = int(info['dllBases'][2], 0)
        driver.relocate_image(base)  # In-memory relocation, as in the translator.
        lists = []
        for index in range(256):
            address = 0x5563e8 + 20 * index
            words = struct.unpack('<5I', exe.get_data(address - 0x400000, 20))
            if not words[0]:
                break
            raw = exe.get_data(words[0] - 0x400000, 128)
            if b'\0' not in raw:
                raise ValueError('Unterminated menu-list name')
            lists.append(dict(entry=hex(address), name=raw.split(b'\0', 1)[0].decode('ascii'),
                              labels=hex(words[1]), variable=hex(words[4])))
        else:
            raise ValueError('Menu-list terminator not found')
        required = {'winsize', 'cardetail', 'mirrorlevel', 'rearcamera', 'fog', 'viewangle',
                    'widescreen', 'hudtypesingle', 'hudtypesplit'}
        if not required <= {r['name'] for r in lists}:
            raise ValueError('Graphics menu bindings differ from the inspected Modern image')
        modes = []
        for index in range(1, 17):
            words = struct.unpack('<10I', driver.get_data(0xfe18 + 40 * index, 40))
            code, = struct.unpack('<I', driver.get_data(0x100e8 + 4 * index, 4))
            modes.append(dict(index=index, width=words[0], height=words[1], bpp=words[2],
                              flags=words[4], colorBuffers=words[5], auxBuffers=words[6], glideCode=hex(code)))
        decoder = Cs(CS_ARCH_X86, CS_MODE_32)
        instructions = []
        # Known instruction boundaries, not a speculative decode from adjacent data.
        for start, size in [(0x4bee60, 0x43), (0x4dbc48, 0x76)]:
            instructions.extend(dict(address=hex(i.address), instruction=i.mnemonic + ' ' + i.op_str)
                                for i in decoder.disasm(exe.get_data(start - 0x400000, size), start))
        result = dict(inputs=info['inputs'], driverBase=hex(base), menuListCount=len(lists),
                      graphicsLists=[r for r in lists if r['name'] in required],
                      rawDriverModes=modes, modePredicateAndFov=instructions,
                      caveat='Raw table entries precede THRASH_about recomputation/filtering; no mode or effect is declared validated.')
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text(json.dumps(result, indent=2) + '\n')
        print(f'Verified {len(lists)} menu lists, {len(modes)} raw driver modes and PE graphics instruction boundaries.')
    finally:
        exe.close()
        driver.close()


if __name__ == '__main__':
    main()
