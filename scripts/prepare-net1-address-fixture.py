#!/usr/bin/env python3
"""Extract pinned address instructions and the REAL PE IAT for a no-game ABI test."""
import argparse
import importlib.util
import json
from pathlib import Path
import re
import sys
import struct
from modern_inputs import LAYOUT, fingerprint, require_ignored_destination, verify_generation

ROOT = Path(__file__).resolve().parents[1]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--game', type=Path, required=True)
    p.add_argument('--binary', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    a = p.parse_args()
    verify_generation(a.game)
    if fingerprint(a.binary) != LAYOUT['binaries']['nfs3.exe']:
        p.error('Only the pinned Modern executable is accepted')
    out = require_ignored_destination(a.output)
    sys.path.insert(0, str(ROOT))
    sys.path.insert(0, str(ROOT / 'disasm'))
    from disasm import pefile
    pe = pefile.PE(str(a.binary))
    constructor = (a.game / 'nfs3hp.cpp').read_text()
    tokens = {name: int(addr, 16) for addr, name in re.findall(
        r'registerMethod\(0x([0-9a-f]+), \{"<wsock32>([^" ]+)"', constructor)}
    imports = [(imp.address, tokens[imp.name.decode()])
               for dll in pe.DIRECTORY_ENTRY_IMPORT if dll.dll.lower() == b'wsock32.dll'
               for imp in dll.imports]
    addresses = {0x43f680, 0x444c10, 0x4446c0, 0x49ea70, 0x4a2f50,
                 0x43fd10, 0x4f5050, 0x4f7670, 0x533df0, 0x533dfc,
                 0x533df6, 0x533e4a, 0x4e070c, 0x4e0721, 0x4ea4f0, 0x50356d,
                 0x4f6490, 0x533eaa, 0x533e44, 0x533ea4,0x4f6510,0x533e50,0x533e56,
                 0x4a6440,0x4a68d0,0x4a65b0,0x4a64c0,0x4e7630,0x4f6570}
    join_source=(a.game/'nfs3hp.25.cpp').read_text()
    poll=join_source[join_source.index('L_0x0049e91f:'):join_source.index('L_0x0049e93c:')]
    # One original native polling iteration, with harness exits instead of
    # jumps to the next iteration, cancellation UI, or later version subsystem.
    poll=poll.replace('L_0x0049e91f:\n','',1).replace('goto L_0x0049e970;','return PollResult::Advanced;').replace('goto L_0x0049e93c;','return PollResult::Cancelled;').replace('goto L_0x0049e91f;','return PollResult::Pending;').replace('if (cpu.terminate) return;','if (cpu.terminate) return PollResult::Terminated;')
    state_callback=struct.unpack('<I',pe.get_data(0x55ecc0-pe.OPTIONAL_HEADER.ImageBase,4))[0]
    if state_callback!=0x4a68d0:raise ValueError('Pinned EA state callback changed')
    functions = {}
    for source in a.game.glob('nfs3hp.*.cpp'):
        text = source.read_text()
        for m in re.finditer(r'void Application::sub_([a-f0-9]+)\(WinApplication\* app, x86::CPU& cpu\)\n\{', text):
            address = int(m[1], 16)
            if address in addresses:
                functions[address] = text[m.start():text.index('\n}\n', m.end()) + 3]
    if set(functions) != addresses:
        raise ValueError('Missing pinned address functions')
    spec = importlib.util.spec_from_file_location('address_adapter', ROOT / 'scripts/prepare-net1-address-profile.py')
    adapter = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(adapter)
    lines = ['#pragma once', '#include <lib/winapp.h>']
    for namespace, corrected in [('net1_address_original', False), ('net1_address_corrected', True)]:
        bodies = dict(functions)
        if corrected:
            bodies[0x4f7670] = adapter.adapt_converter(bodies[0x4f7670])
            bodies[0x4f6510] = adapter.adapt_socket_setup(bodies[0x4f6510])
        calls = {int(x, 16) for body in bodies.values() for x in re.findall(r'sub_([0-9a-f]+)\(app, cpu\)', body)}
        lines += [f'namespace {namespace} {{', 'using win32::WinApplication;',
                  'void observe(WinApplication*,x86::CPU&,uint32_t);',
                  'enum class PollResult {Pending,Advanced,Cancelled,Terminated};','struct Methods {',
                  'static PollResult joinPollIteration(WinApplication*,x86::CPU&);']
        lines += [f'static void sub_{v:x}(WinApplication*,x86::CPU&);' for v in sorted(addresses | calls)]
        lines += ['};', 'inline void installIat(WinApplication* app) {']
        lines += [f'app->getMemory<uint32_t>(0x{addr:x})=0x{token:x};' for addr, token in imports]
        lines += [f'app->getMemory<uint32_t>(0x55ecc0)=0x{state_callback:x}; // Actual PE dispatch table, type 1']
        lines += ['}']
        observed_poll=adapter.adapt_join_admission(poll) if corrected else poll
        lines += ['inline PollResult Methods::joinPollIteration(WinApplication* app,x86::CPU& cpu) {',observed_poll,'return PollResult::Cancelled;','}']
        for body in bodies.values():
            body = body.replace('void Application::', 'inline void Methods::', 1)
            marker = '    // 0043f6f0  '
            body = body.replace(marker, '    observe(app,cpu,0x43f6f0);if(cpu.terminate)return;\n' + marker)
            lines.append(body)
        for v in sorted(calls - addresses):
            lines.append(f'inline void Methods::sub_{v:x}(WinApplication*,x86::CPU&) {{ std::fprintf(stderr,"Unexercised fixture boundary {v:x}\\n");std::abort(); }}')
        lines += ['}']
    out.mkdir()
    (out / 'net1_address_fixture.h').write_text('\n'.join(lines) + '\n')
    (out / 'evidence.json').write_text(json.dumps({'binary': fingerprint(a.binary),
        'source': str(a.game.resolve()), 'functions': sorted(hex(v) for v in addresses),
        'imports': [[hex(addr), hex(token)] for addr, token in imports],
        'sessionCallback': {'tableAddress':'0x55ecc0','type':1,'target':hex(state_callback)},
        'scope': 'Original and NET-1-adapted instructions, real PE IAT, actual NET-1 stdcall adapters; no game/UI success simulated'}, indent=2) + '\n')
    print(out)


if __name__ == '__main__':
    main()
