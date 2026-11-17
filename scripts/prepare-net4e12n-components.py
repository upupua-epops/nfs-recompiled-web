#!/usr/bin/env python3
"""Isolated extension of the existing pinned native component fixture.

Adds direct whole-barrier calls with explicit audited argument/caller fixtures.
Does NOT execute/simulate the native menu coordinator or world.
"""
from pathlib import Path
import argparse,hashlib,json,shutil
p=argparse.ArgumentParser();p.add_argument('--source',type=Path,required=True);p.add_argument('--output',type=Path,required=True);a=p.parse_args()
assert not a.output.exists();shutil.copytree(a.source,a.output)
f=a.output/'net2h_fixture.h';s=f.read_text();assert s.count('net4e12c::pendingAdmission')==2
s=s.replace('net4e12c::pendingAdmission','net4e12n::pendingAdmission').replace('net4e12c::checkpoint','net4e12n::checkpoint')
# Existing fixture uses its independent test observer, not the production C hooks.
import re
s=re.sub(r'(    net4d5btest::checkpoint\(app,cpu,(0x[0-9a-f]+)\);)',r'    net4e12n::observeOnly(app,cpu,\2);\n\1',s);f.write_text(s)
f=a.output/'net4d4a_control.h';s=f.read_text();needle='  default:assert(false);';assert s.count(needle)==1
s=s.replace(needle,'''  // Direct whole original barrier component. Caller/action arguments below are
  // an explicit audited test fixture, NOT an execution of sub_4c5720 or a menu.
  // No participant, request, ACK, connection, clock or cancel field is written.
  case 23:case 24:case 25:case 26:{const auto before=cpu;
   const bool results=cmd.op==23||cmd.op==25;
   cpu.eax=20;cpu.edx=results?11:10;cpu.esi=results?3:2;
   const bool host=uint16_t(app->getMemory<uint16_t>(0x7a22da))!=0;
   if(host&&cmd.op<25){net4e12n::Scope scope(app,cpu,results?0x4c594c:0x4c58cc);
    cpu.esp-=4;net2h::Methods::sub_4a6a10(app,cpu);
   }else{cpu.esp-=4;net2h::Methods::sub_4a6a10(app,cpu);}
   assert(cpu.esp==before.esp);result=cpu.eax;cpu=before;break;}
'''+needle);f.write_text(s)
f=a.output/'evidence.json';j=json.loads(f.read_text())
for key,name in [('generatedHeader','net2h_fixture.h'),('control','net4d4a_control.h')]:j[key]['sha256']=hashlib.sha256((a.output/name).read_bytes()).hexdigest()
j['net4e12n']={'coverage':'Direct whole original sub_4a6a10(20,11/10); explicit audited caller/action fixture, NOT world/menu','source':str(a.source),'scriptSHA256':hashlib.sha256(Path(__file__).read_bytes()).hexdigest()}
f.write_text(json.dumps(j,indent=2)+'\n')
