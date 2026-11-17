#!/usr/bin/env python3
"""Reuse original frontend/Loading fixture; add whole original teardown, not a world."""
from pathlib import Path
import argparse,hashlib,json,re,shutil,sys
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--source',type=Path,required=True);p.add_argument('--profile',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args();assert not a.output.exists()
info=json.loads((a.source/'evidence.json').read_text())
for k,n in [('generatedHeader','net2h_fixture.h'),('control','net4d4a_control.h'),('mappedImage','guest-image.bin')]:assert hashlib.sha256((a.source/n).read_bytes()).hexdigest()==info[k]['sha256']
shutil.copytree(a.source,a.output);f=a.output/'net2h_fixture.h';s=f.read_text();assert 'inline void Methods::sub_4c5560(' not in s
original=(a.profile/'nfs3hp.30.cpp').read_text();begin=original.index('void Application::sub_4c5560(');end=original.index('\nvoid Application::',begin+10);body=original[begin:end].replace('void Application::','inline void Methods::')
# Verify every native encoding in the added whole function against the PE.
sys.path.insert(0,str(ROOT/'disasm'));import pefile
pe=pefile.PE(str(ROOT/'local/web-data-modern/nfs3.exe'));checked=[]
for pc,raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',body):
 b=bytes.fromhex(raw);assert pe.get_data(int(pc,16)-0x400000,len(b))==b;checked.append(pc)
s=s.replace('struct Methods {','struct Methods {\nstatic void sub_4c5560(WinApplication*,x86::CPU&);',1)
s=s.replace('inline void Methods::sub_4c55a0(',body+'\ninline void Methods::sub_4c55a0(',1)
# Observe actual cleanup continuation without pretending it is a results screen.
s=s.replace('    net1::postFinishCheckpoint(app,cpu,0x4c5573);','    net1::postFinishCheckpoint(app,cpu,0x4c5573);\n    std::printf("NET4E12R-CLEANUP before input=%u\\n",uint32_t(app->getMemory<uint32_t>(0x560100)));')
s=s.replace('    net1::postFinishCheckpoint(app,cpu,0x4c559d);','    net1::postFinishCheckpoint(app,cpu,0x4c559d);\n    std::printf("NET4E12R-CLEANUP after input=%u\\n",uint32_t(app->getMemory<uint32_t>(0x560100)));')
assert s.count('net4e12n::pendingAdmission')==2;s=s.replace('net4e12n::pendingAdmission','net4e12r::pendingAdmission')
s=re.sub(r'(    net4e12n::observeOnly\(app,cpu,(0x[0-9a-f]+)\);)',r'    net4e12r::observeOnly(app,cpu,\2);\n\1',s)
needle='inline void installNative(WinApplication* app)';assert needle in s
# Method is invoked directly by the control, no replacement native registration.
f.write_text(s)
f=a.output/'net4d4a_control.h';s=f.read_text();needle='  default:assert(false);';assert s.count(needle)==1
s=s.replace(needle,'''  // Native teardown caller, initialized by original input5/6 first. Test mask
  // controls only the new policy; never participants, request, ACK or clocks.
  case 27:case 28:case 29:case 30:{const auto before=cpu;
   const auto mask=cmd.op==27?3u:cmd.op==28?0u:cmd.op==29?2u:1u;
   net4e12r::policyMask=mask;cpu.esp-=4;net2h::Methods::sub_4c5560(app,cpu);
   assert(cpu.esp==before.esp);assert(cpu.edx==before.edx&&cpu.ebp==before.ebp);
   assert(U(app->getMemory<U>(0x560100))==0);
   result=cpu.eax;cpu=before;net4e12r::policyMask=3;break;}
'''+needle);f.write_text(s)
for k,n in [('generatedHeader','net2h_fixture.h'),('control','net4d4a_control.h')]:info[k]['sha256']=hashlib.sha256((a.output/n).read_bytes()).hexdigest()
info['net4e12r']={'coverage':'whole original 4c5560 teardown, original input initialization and real native TCP; not a race/results world','nativeInstructionPCs':checked,'source':str(a.source)}
(a.output/'evidence.json').write_text(json.dumps(info,indent=2)+'\n')
