#!/usr/bin/env python3
"""Experimental HOST Client-Server menu scopes; original native instructions unchanged."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('runtime8_base',ROOT/'scripts/prepare-net4e12l-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
PREFIX='#include "net4e12n/observe.h"\n'
def adapt(s,part):
 if 'net4e12n::' in s:raise ValueError('Already adapted')
 if part==27:
  assert s.count('net4e12c::pendingAdmission(app,cpu,')==2
  s=s.replace('net4e12c::pendingAdmission(app,cpu,','net4e12n::pendingAdmission(app,cpu,')
 if part==30:
  for pc,b in [('4c594c','e8bf10feff'),('4c58cc','e83f11feff')]:
   call=f'    // 00{pc}  {b}             -call 0x4a6a10\n    cpu.esp -= 4;\n    sub_4a6a10(app, cpu);\n    if (cpu.terminate) return;\n'
   assert s.count(call)==1,pc
   s=s.replace(call,f'    {{ net4e12n::Scope net4e12n_scope(app,cpu,0x{pc});\n'+call+'    }\n')
  anchor='    // 004c58d1 ';assert s.count(anchor)==1;s=s.replace(anchor,'    net4e12n::checkpoint(app,cpu,0x4c58d1);\n'+anchor)
 return PREFIX+s.replace('net4e12c::checkpoint(app,cpu,','net4e12n::checkpoint(app,cpu,')
def inputs():return {'net4e12nAdapter':fingerprint(Path(__file__)),'net4e12nAdmission':fingerprint(ROOT/'experiments/net4e12n/admission.h'),'net4e12nObserver':fingerprint(ROOT/'experiments/net4e12n/observe.h'),'net4e12nVmHandoff':fingerprint(ROOT/'experiments/net1/barrier_vm_handoff.h')}
def verify(path):
 info=base.verify(path)
 for k,v in inputs().items():
  if info.get(k)!=v:raise ValueError('Changed HOST menu profile: '+k)
 if info.get('net4e12nCallsites')!=['0x4c594c','0x4c58cc']:raise ValueError('Unexpected callsites')
 return info
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  for part in [27,30]:
   name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
  info.update(inputs(),net4e12nCallsites=['0x4c594c','0x4c58cc'],net4e12nScope='HOST CS all-active N=3..8 action3 ACK11 and action2 ACK10 only')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
