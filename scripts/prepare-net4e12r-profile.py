#!/usr/bin/env python3
"""Exact bilateral Finish7 scope on the verified P profile; no native edits."""
from pathlib import Path
import argparse,importlib.util,json,shutil
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('p_base',ROOT/'scripts/prepare-net4e12p-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
def adapt(s,part):
 if part==30:
  old='net1::BarrierCallScope net2i_scope(app,cpu,0x4c556e,net1::barriers::CallKind::Finish);'
  assert s.count(old)==1;s=s.replace(old,'net4e12r::Scope net2i_scope(app,cpu,0x4c556e);')
 if part==27:
  assert s.count('net4e12n::pendingAdmission(app,cpu,')==2
  s=s.replace('net4e12n::pendingAdmission(app,cpu,','net4e12r::pendingAdmission(app,cpu,')
 return '#include "net4e12r/observe.h"\n'+s.replace('net4e12p::priorCheckpoint(app,cpu,','net4e12r::checkpoint(app,cpu,')
def inputs():return {n:fingerprint(ROOT/n) for n in ['scripts/prepare-net4e12r-profile.py','experiments/net4e12r/admission.h','experiments/net4e12r/observe.h','experiments/net1/barrier_vm_handoff.h']}
def verify(p):
 info=base.verify(p)
 if info.get('net4e12rInputs')!=inputs():raise ValueError('Changed Finish7 profile; generate a new directory')
 if info.get('net4e12rCallsite')!='0x4c556e':raise ValueError('Unexpected Finish7 site')
 return info
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  for part in [27,30,42]:
   name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
  info.update(net4e12rInputs=inputs(),net4e12rCallsite='0x4c556e',net4e12rScope='Client-Server HOST/CLIENT Finish7(120,7) only; N2 delegated')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
