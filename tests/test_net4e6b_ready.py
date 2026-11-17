#!/usr/bin/env python3
"""Offline provenance checks; never constructs/delivers Ready or invokes EA."""
from pathlib import Path
import hashlib,json,re,sys
ROOT=Path(__file__).resolve().parents[1]
overlay=Path(sys.argv[1]).resolve()
m=json.loads((overlay/'overlay.json').read_text())
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
for n,h in m['inputs'].items():assert sha(ROOT/n)==h,n
for n,h in m['outputs'].items():assert sha(overlay/n)==h,n
original=(ROOT/'experiments/net1/guest.cpp').read_text();text=original
for edit in m['edits']:
 assert text.count(edit['before'])==1
 text=text.replace(edit['before'],edit['after'])
inverse=text
for edit in reversed(m['edits']):
 assert inverse.count(edit['after'])==1
 inverse=inverse.replace(edit['after'],edit['before'])
assert inverse==original
def include(match):
 n=match[1];target=overlay/'stream.h' if n=='stream.h' else (ROOT/'experiments/net1'/n).resolve()
 return '#include "'+str(target)+'"'
expected='#include "'+str(ROOT/'experiments/net4e6b/trace.h')+'"\n'+re.sub(r'#include "([^"\n]+)"',include,text)
assert (overlay/'guest.cpp').read_text()==expected
stream=(ROOT/'experiments/net1/stream.h').read_text()
assert (overlay/'stream.h').read_text().replace('++revision;if(m.op==Ready)readytrace::state(readytrace::ReadyPublished,ready,dead,revision);changed.notify_all();','++revision;changed.notify_all();')==stream
# Instrumentation changes neither proxy setup order nor dispatch calls/count.
for needle in ['emscripten_websocket_new(', 'emscripten_websocket_set_onopen_callback_on_thread(', 'emscripten_websocket_set_onmessage_callback_on_thread(', 'emscripten_websocket_send_binary(', 'transport.receive(m)', 'roleControl(m)', 'a->unlockContext(cpu)', 'a->lockContext(cpu)']:
 assert text.count(needle)==original.count(needle),needle
assert text.index('set_onopen_callback_on_thread')<text.index('set_onmessage_callback_on_thread')
print('NET-4E6B provenance passed: all inputs/outputs pinned, guest overlay reversible, stream publication and native dispatch/order preserved.')
