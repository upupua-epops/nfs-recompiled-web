#!/usr/bin/env python3
"""Generate a reversible, private source overlay for Ready observations only."""
from pathlib import Path
import argparse,hashlib,json,re
ROOT=Path(__file__).resolve().parents[1]
def sha(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
 p=argparse.ArgumentParser();p.add_argument('output',type=Path);a=p.parse_args()
 out=a.output.resolve();assert out.is_relative_to(ROOT/'local') and not out.exists()
 out.mkdir(parents=True)
 manifest={'scope':'Ready diagnostics only; no admission or native instruction changes','inputs':{},'edits':[]}
 def absolute_includes(text,original,overrides=None):
  overrides=overrides or {}
  def replace(m):
   name=m[1];target=overrides.get(name,(original.parent/name).resolve())
   return '#include "'+str(target)+'"'
  return re.sub(r'#include "([^"\n]+)"',replace,text)
 def edit(s,before,after):
  assert s.count(before)==1,(before[:110],s.count(before))
  manifest['edits'].append({'before':before,'after':after});return s.replace(before,after)
 src=ROOT/'experiments/net1/guest.cpp';original=src.read_text();s=original
 # Each guard evaluates the existing native condition once, preserving short circuit.
 for name,ev in [('openCallback','OpenEntry'),('messageCallback','MessageEntry'),('closeCallback','CloseEntry'),('errorCallback','ErrorEntry')]:
  begin=s.index('static bool '+name+'(');end=s.index('\n}',begin)+2 if name in ('openCallback','messageCallback') else s.index('\n',begin)
  block=s[begin:end];old='if(e->socket!=websocket)return true;'
  assert block.count(old)==1,name
  new='const auto activeSocket=websocket.load();readytrace::record(readytrace::'+ev+',e->socket,activeSocket);\n if(!readytrace::decision(readytrace::'+('OpenSocketGuard' if name=='openCallback' else 'SocketGuard')+',e->socket==activeSocket,e->socket,activeSocket))return true;'
  s=edit(s,block,block.replace(old,new))
 s=edit(s,'if(selected<0){','if(!readytrace::decision(readytrace::OpenRoleGuard,selected>=0,0,0,U(selected))){')
 s=edit(s,'auto bytes=hello.encode();emscripten_websocket_send_binary','readytrace::record(readytrace::HelloSend,0,websocket);auto bytes=hello.encode();emscripten_websocket_send_binary')
 s=edit(s,'Message m;if(e->isText || !Message::decode(static_cast<uint8_t*>(e->data),e->numBytes,m)){',
 'Message m;const bool decoded=!e->isText && Message::decode(static_cast<uint8_t*>(e->data),e->numBytes,m);readytrace::record(readytrace::DecodeGuard,e->socket,activeSocket,U(decoded),U(e->isText),e->numBytes,decoded?m.op:0);if(!decoded){')
 s=edit(s,'if(roleControl(m))return true;','if(roleControl(m)){readytrace::record(readytrace::RoleConsumed,e->socket,activeSocket,m.op);return true;}')
 s=edit(s,' transport.receive(m);',' readytrace::record(readytrace::TransportEnter,e->socket,activeSocket,m.op);transport.receive(m);readytrace::record(readytrace::TransportReturn,e->socket,activeSocket,m.op);')
 s=edit(s,'if(version!=0x101)return 10092;if(!range(output,sizeof(wsock32::WSADATA)))return 10014;',
 '++readytrace::invocation;readytrace::record(readytrace::StartupEnter,0,websocket,version,output,U(cpu.terminate));if(!readytrace::decision(readytrace::VersionGuard,version==0x101))return 10092;if(!readytrace::decision(readytrace::RangeGuard,range(output,sizeof(wsock32::WSADATA))))return 10014;')
 s=edit(s,'if(!emscripten_websocket_is_supported())return 10091;','if(!readytrace::decision(readytrace::SupportGuard,emscripten_websocket_is_supported()))return 10091;')
 s=edit(s,'websocket=emscripten_websocket_new(&attrs);if(websocket<=0)return 10091;',
 '++readytrace::generation;readytrace::record(readytrace::CreateBegin);websocket=emscripten_websocket_new(&attrs);readytrace::record(readytrace::CreateEnd,0,websocket);if(websocket<=0)return 10091;')
 for i,kind in enumerate(['open','message','close','error'],1):
  line=f'emscripten_websocket_set_on{kind}_callback_on_thread(websocket,nullptr,{kind}Callback,main);'
  s=edit(s,line,f'{{const auto result={line[:-1]};readytrace::record(readytrace::InstallResult,0,websocket,{i},U(result));}}')
 s=edit(s,'std::lock_guard<std::mutex> lock(transport.mutex);if(transport.ready)break;if(transport.dead)return 10091;rev=transport.revision;',
 'std::lock_guard<std::mutex> lock(transport.mutex);readytrace::state(readytrace::StartupObserve,transport.ready,transport.dead,transport.revision);if(transport.ready)break;if(transport.dead){readytrace::record(readytrace::StartupDead);return 10091;}rev=transport.revision;')
 s=edit(s,'std::fputs("[net1-error] relay startup timeout; no Winsock success\\n",stderr);',
 'readytrace::record(readytrace::StartupTimeout);std::fputs("[net1-error] relay startup timeout; no Winsock success\\n",stderr);')
 s=edit(s,'std::memcpy(&a->getMemory<char>(output),&data,sizeof(data));++startups;',
 'std::memcpy(&a->getMemory<char>(output),&data,sizeof(data));readytrace::record(readytrace::StartupSuccess);++startups;')
 s=edit(s,'static int cleanup(WinApplication*,x86::CPU&){','static int cleanup(WinApplication*,x86::CPU&){readytrace::record(readytrace::CleanupEnter,0,websocket,startups);')
 s=edit(s,'const auto old=websocket.exchange(0);','const auto old=websocket.exchange(0);readytrace::record(readytrace::CleanupSocket,old,0);')
 s=edit(s,'transport.ready=false;transport.dead=false;','transport.ready=false;transport.dead=false;readytrace::state(readytrace::CleanupReset,transport.ready,transport.dead,transport.revision);')
 s=edit(s,'const bool held=a->executionContextHeld(cpu);if(held)a->unlockContext(cpu);',
 'const bool held=a->executionContextHeld(cpu);readytrace::record(readytrace::WaitRelease,0,websocket,U(held),U(cpu.terminate));if(held)a->unlockContext(cpu);readytrace::record(readytrace::WaitTransport);')
 s=edit(s,'if(witness){++witness->woke;witness->stage=3;}','readytrace::record(readytrace::WaitWake);if(witness){++witness->woke;witness->stage=3;}')
 s=edit(s,'if(held)a->lockContext(cpu);','readytrace::record(readytrace::WaitReadmit);if(held)a->lockContext(cpu);readytrace::record(readytrace::WaitDone,0,websocket,U(cpu.terminate));')
 # Verify reversibility before path-only include redirection.
 stripped=s
 for e in reversed(manifest['edits']):assert stripped.count(e['after'])==1;stripped=stripped.replace(e['after'],e['before'])
 assert stripped==original
 stream=ROOT/'experiments/net1/stream.h';text=stream.read_text();anchor='++revision;changed.notify_all();\n    }'
 assert text.count(anchor)==1
 text=text.replace(anchor,'++revision;if(m.op==Ready)readytrace::state(readytrace::ReadyPublished,ready,dead,revision);changed.notify_all();\n    }')
 (out/'stream.h').write_text(text)
 s='#include "'+str(ROOT/'experiments/net4e6b/trace.h')+'"\n'+absolute_includes(s,src,{'stream.h':out/'stream.h'})
 (out/'guest.cpp').write_text(s)
 original_test=ROOT/'tests/net4d1_start.cpp';test=absolute_includes(original_test.read_text(),original_test,{'../experiments/net1/guest.cpp':out/'guest.cpp'})
 anchor='std::puts("NET4D1-READY");';assert test.count(anchor)==1
 test=test.replace(anchor,'readytrace::record(readytrace::HarnessReady);'+anchor)
 (out/'net4d1_start.cpp').write_text(test)
 (out/'net4d2b_race.cpp').write_text('#include "'+str(ROOT/'experiments/net4d2b/admission.h')+'"\n#define NFS_NET4D1B_BOOTSTRAP 1\n#include "'+str(out/'net4d1_start.cpp')+'"\n')
 for path in [src,stream,original_test,ROOT/'experiments/net4e6b/trace.h']:
  manifest['inputs'][str(path.relative_to(ROOT))]=sha(path)
 manifest['reversibleGuestOverlay']=True
 manifest['outputs']={x.name:sha(x) for x in out.iterdir() if x.is_file()}
 (out/'overlay.json').write_text(json.dumps(manifest,indent=2)+'\n')
 print('Private reversible Ready overlay:',out)
if __name__=='__main__':main()
