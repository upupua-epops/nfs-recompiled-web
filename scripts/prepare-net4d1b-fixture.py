#!/usr/bin/env python3
"""Test-only native frontend dependency fixture; whole functions, fatal boundaries."""
import argparse
import importlib.util
import json
import re
import struct
import sys
from pathlib import Path
from modern_inputs import fingerprint
from net2i_profile import scope_sites, pending_hooks

ROOT = Path(__file__).resolve().parents[1]
SEEDS = {0x4a6e10, 0x4a6e68, 0x4a6ec4, 0x43bcf0, 0x439d90,
         0x49abd0, 0x439a50, 0x438bd0, 0x4ff0f4,
         0x4d1750, 0x449510, 0x442a40, 0x461270, 0x4ff338, 0x4ff41c}
BOUNDARIES = {0x4e1620, 0x4e1890, 0x401010, 0x444be0}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ['game', 'binary', 'output']:
        parser.add_argument('--'+name, type=Path, required=True)
    args = parser.parse_args()
    sys.path.insert(0, str(ROOT/'disasm'))
    import pefile
    pe = pefile.PE(str(args.binary))
    # Real CRT indirect callbacks reached at 509255/5092ef, not invented no-ops.
    # The pinned target's original instruction is RET and is translated as-is.
    callback_slots = {hex(slot): hex(struct.unpack('<I', pe.get_data(slot-0x400000, 4))[0])
                      for slot in [0x567778, 0x56777c]}
    assert set(callback_slots.values()) == {'0x4ff0f4'}
    functions = {}
    for file in args.game.glob('nfs3hp.*.cpp'):
        text = file.read_text()
        for hit in re.finditer(r'void Application::sub_([0-9a-f]+)\(', text):
            functions[int(hit[1], 16)] = text[hit.start():text.index('\n}\n', hit.end())+3]
    selected = set(SEEDS)
    switch_slots = {}
    for i in range(7):
        slot=0x449218+4*i
        target=struct.unpack('<I',pe.get_data(slot-0x400000,4))[0]
        switch_slots[hex(slot)]=hex(target)
        if target in functions:
            selected.add(target)
        else:
            assert f'case 0x{target:08x}:' in functions[0x449240]
    crt_initializers = {}
    for slot in range(0x56b7de,0x56b81a,6):
        raw=pe.get_data(slot-0x400000,6)
        target=struct.unpack('<I',raw[2:])[0]
        assert target in functions
        crt_initializers[hex(slot)]=raw.hex();selected.add(target)
    indirect_slots = {}
    while True:
        previous = set(selected)
        for fn in previous:
            body = functions[fn]
            targets = re.findall(r'sub_([0-9a-f]+)\(app, cpu\)', body)
            targets += re.findall(r'[-+]?(?:mov|push) [^\n]*?0x([0-9a-f]+)', body)
            # Include original read-only callback table targets, not guessed
            # successes. Runtime-written/unknown slots remain explicit limits.
            for value in re.findall(r'call dword ptr (?:cs:)?\[0x([0-9a-f]+)\]', body):
                slot = int(value, 16)
                try:
                    data = pe.get_data(slot-0x400000, 4)
                except pefile.PEFormatError:
                    continue
                if len(data) != 4:
                    continue
                target = struct.unpack('<I', data)[0]
                if target in functions and target not in BOUNDARIES:
                    targets.append(f'{target:x}')
                    indirect_slots[hex(slot)] = hex(target)
            selected.update(int(v, 16) for v in targets
                            if int(v, 16) in functions and int(v, 16) not in BOUNDARIES)
        if selected == previous:
            break
    spec = importlib.util.spec_from_file_location(
        'lobby_fixture', ROOT/'scripts/prepare-net4b-lobby-fixture.py')
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    hooks = {0x49abd0, 0x49ac38, 0x49ac78, 0x49acb1, 0x49acc0,
             0x439d90, 0x438b90, 0x439a50, 0x4a6e10, 0x4a6e68, 0x4a6ec4,
             0x43bcf0, 0x439e9a, 0x439f94, 0x43a345}
    hooks.update({0x4a6ab0,0x4a6b87,0x4a60e0,0x4a6c40,0x4a6c8b,0x4a6ccd,0x4a6c38})
    module.main(extra_functions=selected, extra_hooks=hooks)
    header = args.output/'net2h_fixture.h'
    text=pending_hooks(scope_sites(header.read_text(), [0x49acb1, 0x49acc0]))
    # Execute the exact original CRT caller setup through its real initializer.
    # Keep its native stack storage alive for the entire harness thread. This
    # helper is NOT registered as a replacement for the original entry/WinMain.
    body=functions[0x5158a0]
    prefix=body[body.index('{')+1:body.index('    // 005158e5 ')]
    for pc,raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',prefix):
        encoded=bytes.fromhex(raw)
        assert pe.get_data(int(pc,16)-0x400000,len(encoded))==encoded
    prefix=re.sub(r'(?<!::)sub_([0-9a-f]+)\(app, cpu\)',r'Methods::sub_\1(app, cpu)',prefix)
    text+='\nnamespace net2h { inline void enterOriginalCrt(WinApplication* app,x86::CPU& cpu){'+prefix+'\n} }\n'
    header.write_text(text)
    manifest = args.output/'evidence.json'
    info = json.loads(manifest.read_text())
    info.update(scope='Native frontend asset bootstrap dependency probe; no synthetic catalog/player/ready writes',
                generatedHeader=fingerprint(header), wrapper=fingerprint(Path(__file__)),
                frontendSeeds=[hex(x) for x in sorted(SEEDS)],
                originalCRTCallbackSlots=callback_slots,
                originalIndirectSlots=indirect_slots,
                originalPropertySwitch=switch_slots,originalCRTInitializers=crt_initializers,
                originalCRTPrefix=['0x5158a0','0x5158e5 (exclusive; WinMain not called)'],
                frontendClosure=[hex(x) for x in sorted(selected)])
    manifest.write_text(json.dumps(info, indent=2)+'\n')


if __name__ == '__main__':
    main()
