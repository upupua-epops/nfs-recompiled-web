#!/usr/bin/env python3
"""Reuse R frontend/input/teardown; add original Summary helper and action coordinator.

No world/menu simulation. Declared action arguments, original barriers/callbacks,
and whole native callers; missing dependencies fail explicitly.
"""
from pathlib import Path
import argparse, hashlib, json, re, shutil, sys
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--source',type=Path,required=True);p.add_argument('--profile',type=Path,required=True);p.add_argument('--original',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
assert not a.output.exists();info=json.loads((a.source/'evidence.json').read_text())
for k,n in [('generatedHeader','net2h_fixture.h'),('control','net4d4a_control.h'),('mappedImage','guest-image.bin')]:assert hashlib.sha256((a.source/n).read_bytes()).hexdigest()==info[k]['sha256']
shutil.copytree(a.source,a.output)
f=a.output/'net2h_fixture.h';s=f.read_text();checked=[];add=[]
sys.path.insert(0,str(ROOT/'disasm'));import pefile
pe=pefile.PE(str(ROOT/'local/web-data-modern/nfs3.exe'))
for fn,part in [('44e4c0',15),('4c5720',30)]:
 assert 'inline void Methods::sub_'+fn+'(' not in s
 original=(a.profile/f'nfs3hp.{part}.cpp').read_text();start=original.index('void Application::sub_'+fn+'(');end=original.find('\nvoid Application::',start+10)
 body=original[start:end if end>=0 else len(original)].replace('void Application::','inline void Methods::')
 for pc,raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',body):
  b=bytes.fromhex(raw);assert pe.get_data(int(pc,16)-0x400000,len(b))==b;checked.append(pc)
 s=s.replace('struct Methods {',f'struct Methods {{\nstatic void sub_{fn}(WinApplication*,x86::CPU&);',1);add.append(body)
# CLIENT summary response is exactly the original guarded caller fragment,
# entered only after the controller observes the real request33 callback.
original=(a.original/'nfs3hp.12.cpp').read_text();start=original.index('    // 004415c7 ');end=original.index('    // 004415d6 ',start)
client=original[start:end]
for pc,raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',client):
 b=bytes.fromhex(raw);assert pe.get_data(int(pc,16)-0x400000,len(b))==b;checked.append(pc)
client=client.replace('    sub_4a6a10(app, cpu);','    Methods::sub_4a6a10(app, cpu);')
client='inline void summaryClient(WinApplication* app,x86::CPU& cpu){\n'+client+'}\n'
at=s.index('inline void installNative(WinApplication* app)');s=s[:at]+'\n'.join(add)+'\n'+client+s[at:]
assert s.count('net4e12r::pendingAdmission')==2;s=s.replace('net4e12r::pendingAdmission','net4s2::pendingAdmission')
# The independent test observer remains; S2 sees the same original instructions.
s=re.sub(r'(    net4e12r::observeOnly\(app,cpu,(0x[0-9a-f]+)\);)',r'    net4s2::observeOnly(app,cpu,\2);\n\1',s)
f.write_text(s)
f=a.output/'net4d4a_control.h';s=f.read_text();needle='  default:assert(false);';assert s.count(needle)==1
s=s.replace(needle,'''  // Whole native callers, not menus/world. Only declared frontend action4/0.
  // Old-policy switch disables S2 alone; R Finish7 and all native bytes remain.
  case 31:case 32:case 33:case 34:{const auto before=cpu;
   const bool summary=cmd.op==31||cmd.op==33;net4s2::enabled=cmd.op<33;
   const bool host=uint16_t(app->getMemory<uint16_t>(0x7a22da))!=0;
   if(summary){
    if(host){cpu.esp-=4;net2h::Methods::sub_44e4c0(app,cpu);}
    else net2h::summaryClient(app,cpu);
   }else{
    cpu.eax=host?4:0;cpu.esp-=4;net2h::Methods::sub_4c5720(app,cpu);
    assert(cpu.eax==4);std::puts("NET4S2-ACTION4-RETURNED");
    // Explicit chained component: the intervening world-exit parent is not run.
    cpu.esp-=4;net2h::Methods::sub_4c5560(app,cpu);
   }
   assert(cpu.esp==before.esp&&cpu.ebp==before.ebp);
   result=cpu.eax;cpu=before;net4s2::enabled=true;break;}
'''+needle);f.write_text(s)
for k,n in [('generatedHeader','net2h_fixture.h'),('control','net4d4a_control.h')]:info[k]['sha256']=hashlib.sha256((a.output/n).read_bytes()).hexdigest()
info['net4s2']={'coverage':'Whole HOST44e4c0 / CLIENT33 original fragment; whole coordinator4c5720 action4/request32 then explicit whole teardown4c5560. No world/menu replay.', 'instructionPCs':checked,'source':str(a.source),'scriptSHA256':hashlib.sha256(Path(__file__).read_bytes()).hexdigest()}
(a.output/'evidence.json').write_text(json.dumps(info,indent=2)+'\n')
