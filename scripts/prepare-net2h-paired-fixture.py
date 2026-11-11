#!/usr/bin/env python3
"""Generate a TEST-ONLY complete native EA barrier/stream fixture. No game profile."""
import argparse
import json
from pathlib import Path
import re
import struct
import sys
from modern_inputs import LAYOUT, fingerprint, require_ignored_destination, verify_generation

ROOT = Path(__file__).resolve().parents[1]
# Whole functions, not bounded pending polls. Allocation is an explicitly named
# harness MemMap boundary; unrelated/error paths remain fatal, never successes.
FUNCTIONS = {
    0x4a6a10, 0x4a60e0, 0x4a6c40, 0x4a6650, 0x4a6440, 0x4a6410,
    0x4e7630, 0x4f5310, 0x512770, 0x512630, 0x50e1d0, 0x512530,
    0x50e470, 0x50dc00, 0x5123b0, 0x5126f0, 0x512650, 0x5125b0,
    0x512470, 0x4f7030, 0x4f6640, 0x4ea4f0, 0x50356d,
    0x533e26, 0x533e2c, 0x533e38, 0x503281, 0x5033e5,
}
# PC of caller setup, PC immediately after its original CALL, phase, loop index.
CALLS = [
    ('ready60', 0x49aca7, 0x49acb6, 1, 0),
    ('ready30', 0x49acb6, 0x49acc5, 1, 0),
    ('resource0', 0x49baff, 0x49bb0c, 15, 0),
    ('resource1', 0x49baff, 0x49bb0c, 16, 1),
    ('distribute0', 0x49bc33, 0x49bc40, 23, 0),
    ('distribute1', 0x49bc33, 0x49bc40, 24, 1),
    ('resourcesDone', 0x49ace0, 0x49acef, 31, 0),
    ('scene', 0x474ca4, 0x474cb3, 13, 0),
    ('configBegin', 0x4c5efb, 0x4c5f0a, 3, 0),
    ('configEnd', 0x4c5f94, 0x4c5fa3, 4, 0),
    ('inputBegin', 0x4c640e, 0x4c642e, 5, 0),
    ('inputEnd', 0x4c64b1, 0x4c64cd, 6, 0),
]
CLIENT_CALLS = {0x49baff: (0x49bb7b, 0x49bb88),
                0x49bc33: (0x49bc54, 0x49bc61)}
HOOKS = {0x4a6ab0, 0x4a6b87, 0x4a6b67, 0x4a6c19,
         0x4a6c33, 0x4a6c38, 0x4a6c8b, 0x4a6ccd, 0x4a6440}


def generate(game, binary, destination, common_admission=False, runtime8=False, continue_admission=False):
    if runtime8 and not common_admission:
        raise ValueError('Runtime8 requires actual production admission')
    if continue_admission and not common_admission:
        raise ValueError('Continue requires actual production admission')
    verify_generation(game)
    if fingerprint(binary) != LAYOUT['binaries']['nfs3.exe']:
        raise ValueError('Pinned Modern executable required')
    out = require_ignored_destination(destination)
    sys.path.insert(0, str(ROOT / 'disasm'))
    import pefile
    pe = pefile.PE(str(binary))
    functions = {}
    for source in game.glob('nfs3hp.*.cpp'):
        text = source.read_text()
        for match in re.finditer(r'void Application::sub_([0-9a-f]+)\(', text):
            addr = int(match[1], 16)
            functions[addr] = text[match.start():text.index('\n}\n', match.end()) + 3]
    assert FUNCTIONS <= functions.keys()
    # Every reviewed instruction must still match the pinned PE.
    instructions = {}
    for addr in FUNCTIONS:
        for pc, raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]', functions[addr]):
            instructions[int(pc, 16)] = bytes.fromhex(raw)
    for pc, raw in instructions.items():
        assert pe.get_data(pc - pe.OPTIONAL_HEADER.ImageBase, len(raw)) == raw, hex(pc)
    callback = struct.unpack('<I', pe.get_data(0x55eccc - 0x400000, 4))[0]
    assert callback == 0x4a6c40
    assert struct.unpack('<I', pe.get_data(0x566e94 - 0x400000, 4))[0] == 0x4f7030
    constructor = (game / 'nfs3hp.cpp').read_text()
    tokens = {name: int(addr, 16) for addr, name in re.findall(
        r'registerMethod\(0x([0-9a-f]+), \{"<wsock32>([^" ]+)"', constructor)}
    imports = [(imp.address, tokens[imp.name.decode()])
               for dll in pe.DIRECTORY_ENTRY_IMPORT if dll.dll.lower() == b'wsock32.dll'
               for imp in dll.imports]
    calls = {int(x, 16) for addr in FUNCTIONS for x in
             re.findall(r'sub_([0-9a-f]+)\(app, cpu\)', functions[addr])}
    boundaries = calls - FUNCTIONS
    lines = ['#pragma once', '#include <lib/winapp.h>', '#include "guest.h"', 'namespace net2h {',
             'using win32::WinApplication;',
             'void observe(WinApplication*, x86::CPU&, uint32_t);',
             'void boundary(WinApplication*, x86::CPU&, uint32_t);',
             'struct Methods {']
    lines += [f'static void sub_{a:x}(WinApplication*,x86::CPU&);' for a in sorted(FUNCTIONS | calls)]
    lines += ['};', 'inline void installIat(WinApplication* app) {']
    lines += [f'app->getMemory<uint32_t>(0x{a:x})=0x{v:x};' for a, v in imports]
    lines += ['}']
    for a in sorted(FUNCTIONS):
        body = functions[a].replace('void Application::', 'inline void Methods::', 1)
        for pc in HOOKS | ({0x4a6c40} if common_admission else set()):
            body = re.sub(r'(^\s*// '+f'{pc:08x}'+r'  )',
                          f'    observe(app,cpu,0x{pc:x});\n'+r'\1', body, flags=re.M)
        lines += [body]
    lines += [f'inline void Methods::sub_{a:x}(WinApplication* app,x86::CPU& cpu) '
              f'{{ boundary(app,cpu,0x{a:x}); }}' for a in sorted(boundaries)]
    call_rows = []
    for i, (name, start, end, phase, index) in enumerate(CALLS):
        for role in ['host', 'client']:
            lo, hi = CLIENT_CALLS.get(start, (start, end)) if role == 'client' else (start, end)
            owner, body = next((a, b) for a, b in functions.items()
                               if re.search(r'// '+f'{lo:08x}'+r'  ', b)
                               and re.search(r'// '+f'{hi-5:08x}'+r'  .*call 0x4a6a10', b))
            # Slice on instruction comments, preserving all generated operations.
            begin = body.index(f'    // {lo:08x}  ')
            call = body.index(f'    // {hi-5:08x}  ', begin)
            finish = body.index('    if (cpu.terminate) return;', call) + len('    if (cpu.terminate) return;')
            fragment = body[begin:finish]
            if common_admission:
                from net2i_profile import scope_sites
                fragment = scope_sites(fragment, [hi-5],runtime8,continue_admission)
            fragment = fragment.replace('sub_4a6a10(app, cpu)', 'Methods::sub_4a6a10(app, cpu)')
            assert 'goto ' not in fragment
            for pc, raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]', fragment):
                code = bytes.fromhex(raw)
                assert pe.get_data(int(pc, 16)-0x400000, len(code)) == code
                instructions[int(pc, 16)] = code
            encoded = pe.get_data(hi-5-0x400000, 5)
            assert encoded[0] == 0xe8 and hi+struct.unpack('<i', encoded[1:])[0] == 0x4a6a10
            lines += [f'inline void call_{role}_{i}(WinApplication* app,x86::CPU& cpu) {{', fragment, '}']
            call_rows.append({'name': name, 'role': role, 'phase': phase, 'loopIndex': index,
                              'caller': hex(owner), 'callsite': hex(hi-5), 'returnPC': hex(hi)})
    lines += ['struct Invocation {const char* name; uint32_t phase,index,hostPC,clientPC; '
              'void (*host)(WinApplication*,x86::CPU&); void (*client)(WinApplication*,x86::CPU&);};',
              'inline const Invocation sequence[] = {']
    for i, (name, start, end, phase, index) in enumerate(CALLS):
        client_end = CLIENT_CALLS.get(start, (start, end))[1]
        lines += [f'{{"{name}",{phase},{index},0x{end-5:x},0x{client_end-5:x},call_host_{i},call_client_{i}}},']
    lines += ['};', '}']
    out.mkdir()
    (out / 'net2h_fixture.h').write_text('\n'.join(lines)+'\n')
    # PE-backed image and BSS, isolated from game resources and browser databases.
    image = bytearray(pe.OPTIONAL_HEADER.SizeOfImage)
    for s in pe.sections:
        # This PE advertises a large raw size for .bss but has no raw pointer.
        # Treat uninitialized sections as zero, as the game loader does; never
        # shrink the image by assigning a short file slice to a larger range.
        if s.SizeOfRawData and s.PointerToRawData:
            raw = s.get_data()[:s.SizeOfRawData]
            image[s.VirtualAddress:s.VirtualAddress+len(raw)] = raw
    assert len(image) == pe.OPTIONAL_HEADER.SizeOfImage
    (out / 'guest-image.bin').write_bytes(image)
    (out / 'evidence.json').write_text(json.dumps({
        'binary': fingerprint(binary), 'functions': [hex(a) for a in sorted(FUNCTIONS)],
        'generator': fingerprint(Path(__file__)),
        'generationManifest': fingerprint(game / 'generation-info.json'),
        'generatedHeader': fingerprint(out / 'net2h_fixture.h'),
        'mappedImage': fingerprint(out / 'guest-image.bin'),
        'instructionComparisons': len(instructions), 'originalType4Callback': hex(callback),
        'explicitBoundaries': [hex(a) for a in sorted(boundaries)], 'calls': call_rows,
        'coverage': 'whole barrier/send/framing/dispatch functions; caller fragments, not resource loading or game Start',
        'commonAdmission': common_admission,
        'runtime8Admission': runtime8,
        'continueAdmission': continue_admission,
        'commonAdapter': fingerprint(ROOT/'scripts/net2i_profile.py') if common_admission else None,
        'returnAddressWarning': 'Translated CALL reserves stack but does not materialize x86 return PC; explicit host callsite scope required',
    }, indent=2)+'\n')
    print(out)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ['game', 'binary', 'output']:
        parser.add_argument('--'+name, required=True, type=Path)
    parser.add_argument('--common-admission', action='store_true')
    args = parser.parse_args()
    generate(args.game, args.binary, args.output, args.common_admission)
