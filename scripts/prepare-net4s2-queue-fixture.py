#!/usr/bin/env python3
"""S2A: derive an isolated component with the real window-queue prefix only.

Existing fixture, policies and artifacts are read-only. No window worker/world.
"""
from pathlib import Path
import argparse
import hashlib
import json
import re
import shutil
import sys

ROOT = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser(description=__doc__)
for name in ('source', 'original', 'output'):
    p.add_argument('--' + name, type=Path, required=True)
a = p.parse_args()
assert not a.output.exists(), 'Use a new fixture directory'
info = json.loads((a.source / 'evidence.json').read_text())
for key, name in [('generatedHeader', 'net2h_fixture.h'),
                  ('control', 'net4d4a_control.h'), ('mappedImage', 'guest-image.bin')]:
    assert hashlib.sha256((a.source / name).read_bytes()).hexdigest() == info[key]['sha256']
sys.path.insert(0, str(ROOT / 'disasm'))
import pefile
pe = pefile.PE(str(ROOT / 'local/web-data-modern/nfs3.exe'))
assert hashlib.sha256((ROOT / 'local/web-data-modern/nfs3.exe').read_bytes()).hexdigest() == info['binary']['sha256']
header = (a.source / 'net2h_fixture.h').read_text()
functions = {}
for file in a.original.glob('nfs3hp.*.cpp'):
    text = file.read_text()
    hits = list(re.finditer(r'void Application::sub_([0-9a-f]+)\(', text))
    for i, hit in enumerate(hits):
        functions[int(hit[1], 16)] = text[hit.start():hits[i+1].start() if i+1 < len(hits) else len(text)]
body = functions[0x4cd6c0]
prefix = body[body.index('L_entry_0x004cd6c0:'):body.index('L_0x004cd939:')]
assert 'goto L_0x004cd939;' in prefix and '004cd96c' not in prefix
present = {int(x, 16) for x in re.findall(r'inline void Methods::sub_([0-9a-f]+)\(', header)}
needed = {int(x, 16) for x in re.findall(r'\bsub_([0-9a-f]+)\(app, cpu\)', prefix)} - present
# Native sort/search comparator passed as a function pointer by 4cc6d0.
assert 'push 0x4cc650' in functions[0x4cc6d0]
needed.add(0x4cc650)
while True:
    expanded = needed | {int(x, 16) for fn in needed
                         for x in re.findall(r'\bsub_([0-9a-f]+)\(app, cpu\)', functions[fn])} - present
    if expanded == needed:
        break
    needed = expanded
assert 0x4cd6c0 not in needed and 0x4cd4e0 not in needed, 'Never pull in the window worker'
checked = {}
for text in [prefix] + [functions[fn] for fn in sorted(needed)]:
    for pc, raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]', text):
        code = bytes.fromhex(raw)
        assert pe.get_data(int(pc, 16)-0x400000, len(code)) == code
        checked[pc] = raw
declarations = ''.join(f'\nstatic void sub_{fn:x}(WinApplication*,x86::CPU&);' for fn in sorted(needed))
header = header.replace('struct Methods {', 'struct Methods {' + declarations, 1)
extra = '\n'.join(functions[fn].replace('void Application::', 'inline void Methods::') for fn in sorted(needed))
helper = r'''
inline bool queueFresh(WinApplication* app) {
 return !uint8_t(app->getMemory<uint8_t>(0x7f7490)) &&
  !uint32_t(app->getMemory<uint32_t>(0x7f7478)) &&
  !uint32_t(app->getMemory<uint32_t>(0x7f7474)) &&
  !uint32_t(app->getMemory<uint32_t>(0x7f747c)) &&
  !uint32_t(app->getMemory<uint32_t>(0x7f7480));
}
inline void queuePrefix(WinApplication* app,x86::CPU& cpu) {
 assert(app->executionContextHeld(cpu) && queueFresh(app));
 // Declared original helper inputs: 640x480/windowed, not a framebuffer change.
 cpu.eax=640;cpu.edx=480;cpu.ebx=1;cpu.esp-=4;
 goto L_entry_0x004cd6c0;
'''
helper += re.sub(r'(?<!::)\bsub_([0-9a-f]+)\(app, cpu\)', r'Methods::sub_\1(app, cpu)', prefix)
helper += r'''
L_0x004cd97c:
 assert(false && "Unexpected already-initialized native route");std::abort();
L_0x004cd939:
 // Explicit component boundary before any window-thread creation. No guest RET.
 const uint32_t object=app->getMemory<uint32_t>(0x7f7478);
 assert(object && win32::MemMap::containsRange(object,24));
 win32::Mutex* mutex=app->getMemory<win32::Mutex*>(object);
 assert(mutex && app->getResource(mutex->getResourceIndex())==mutex);
 assert(uint32_t(app->getMemory<uint32_t>(0x7f7480))==32);
 assert(!uint32_t(app->getMemory<uint32_t>(0x7f7474)) && !uint32_t(app->getMemory<uint32_t>(0x7f747c)));
 assert(uint8_t(app->getMemory<uint8_t>(0x7f7490))==1 && !queueFresh(app));
 assert(uint32_t(app->getMemory<uint32_t>(0x561268))==27);
 assert(!uint32_t(app->getMemory<uint32_t>(0x9f3d24)) && !uint32_t(app->getMemory<uint32_t>(0x56126c)));
 // Validate actual original registered messages and handlers, not guessed stubs.
 const uint32_t messages[]={1,2,0x1c,5,3,0xf,0x14,0x10,0x112,0x1a,0x102,0x100,0x104,0x101,0x105,0x201,0x207,0x204,0x203,0x209,0x206,0x202,0x208,0x205,0x200,0x218,0x466};
 const uint32_t handlers[]={0x4cccc4,0x4ccce4,0x4ccd04,0x4ccf50,0x4ccf50,0x4cd1f0,0x4cd2a0,0x4ccd5c,0x4cce90,0x4cced0,0x4ccfc0,0x4cd020,0x4cd020,0x4cd0e0,0x4cd0e0,0x4cd130,0x4cd130,0x4cd130,0x4cd130,0x4cd130,0x4cd130,0x4cd190,0x4cd190,0x4cd190,0x4cd190,0x4ccd78,0x4ccd98};
 for(unsigned j=0;j<27;++j){unsigned matches=0;for(unsigned k=0;k<27;++k)
  if(uint32_t(app->getMemory<uint32_t>(0x7f7060+8*k))==messages[j]){
   assert(uint32_t(app->getMemory<uint32_t>(0x7f7064+8*k))==handlers[j]);++matches;
  }assert(matches==1);}
 std::printf("NET4S2-QUEUE-READY object=%u resource=%u capacity=32 read=0 write=0 handlers=27 freshRejected=1 worker=0 window=0\n",object,mutex->getResourceIndex());
 // The original prefix frame stays alive for the component's remaining lifetime.
}
'''
at = header.index('inline void installNative(WinApplication* app)')
header = header[:at] + extra + '\n' + helper + '\n' + header[at:]
install = 'inline void installNative(WinApplication* app){'
assert header.count(install) == 1
registrations = ''.join(f'\napp->registerMethod(0x{fn:x},{{"original queue helper {fn:x}",Methods::sub_{fn:x}}});'
                        for fn in sorted(needed))
header = header.replace(install, install + registrations, 1)
# Read-only one-shot witnesses at the actual coordinator instructions.
for pc, label in [('004c590c', 'CALL32'), ('004c5911', 'RETURN32')]:
    needle = f'    // {pc} '
    assert header.count(needle) == 1
    witness = (f'    std::printf("NET4S2-{label} machine=%u host=%u eax=%u edx=%u action=%u\\n",'
               'uint16_t(app->getMemory<uint16_t>(0x7a2278)),uint16_t(app->getMemory<uint16_t>(0x7a22da)),'
               'uint32_t(cpu.eax),uint32_t(cpu.edx),uint32_t(cpu.esi));\n')
    header = header.replace(needle, witness + needle, 1)
control = (a.source / 'net4d4a_control.h').read_text()
needle = ' invoke(0x49f150);'
assert control.count(needle) == 1
control = control.replace(needle, ''' // Audited queue prefix, exactly once in a fresh VM; its native frame remains live.
 net2h::queuePrefix(app,cpu);
 const auto queueBefore=cpu;assert(invoke(0x4cc970)==0);
 assert(cpu.esp==queueBefore.esp && cpu.ebp==queueBefore.ebp);
 std::puts("NET4S2-QUEUE-READ PASS original Enter/Leave and empty return0");
''' + needle, 1)
shutil.copytree(a.source, a.output)
(a.output / 'net2h_fixture.h').write_text(header)
(a.output / 'net4d4a_control.h').write_text(control)
for key, name in [('generatedHeader', 'net2h_fixture.h'), ('control', 'net4d4a_control.h')]:
    info[key]['sha256'] = hashlib.sha256((a.output / name).read_bytes()).hexdigest()
info['queuePrefix'] = {'entry':'0x4cd6c0','boundary':'0x4cd939 (exclusive)',
 'addedNativeFunctions':[hex(fn) for fn in sorted(needed)], 'newlyIncludedEncodings':len(checked),
 'encodings':checked, 'source':str(a.source),
 'generatorSHA256':hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
 'scope':'Native prefix and whole helpers; real APIs; no window worker/RET/world'}
(a.output / 'evidence.json').write_text(json.dumps(info,indent=2)+'\n')
print(json.dumps({'fixture':str(a.output),'nativeFunctions':info['queuePrefix']['addedNativeFunctions'],
                  'encodings':len(checked)}))
