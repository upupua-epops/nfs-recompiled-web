#!/usr/bin/env python3
"""Exact HOST33/HOST32 scopes over the preserved R profile; native bytes unchanged."""
from pathlib import Path
import argparse, importlib.util, json, shutil
from modern_inputs import fingerprint, require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('s2_base',ROOT/'scripts/prepare-net4e12r-profile.py')
base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
REPLACEMENTS={
 15:('net1::BarrierCallScope net2i_scope(app,cpu,0x44e4f4,net1::barriers::CallKind::Summary33);',
     'net4s2::Scope net2i_scope(app,cpu,0x44e4c0,0x44e4f4,net1::barriers::CallKind::Summary33);'),
 30:('net1::BarrierCallScope net3a_scope(app,cpu,0x4c590c,net1::barriers::CallKind::EarlyQuit32);',
     'net4s2::Scope net3a_scope(app,cpu,0x4c5720,0x4c590c,net1::barriers::CallKind::EarlyQuit32);')}
def adapt(s,part):
 if part in REPLACEMENTS:
  old,new=REPLACEMENTS[part];assert s.count(old)==1
  fn='44e4c0' if part==15 else '4c5720'
  start=s.index('void Application::sub_'+fn+'(');end=s.find('\nvoid Application::',start+10)
  assert old in s[start:end if end>=0 else len(s)]
  s=s.replace(old,new)
 if part==27:
  assert s.count('net4e12r::pendingAdmission(app,cpu,')==2
  s=s.replace('net4e12r::pendingAdmission(app,cpu,','net4s2::pendingAdmission(app,cpu,')
 return '#include "net4s2/observe.h"\n'+s.replace('net4e12r::checkpoint(app,cpu,','net4s2::checkpoint(app,cpu,')
def inputs():
 return {n:fingerprint(ROOT/n) for n in ['scripts/prepare-net4s2-profile.py','experiments/net4s2/admission.h','experiments/net4s2/observe.h','experiments/net1/barrier_vm_handoff.h']}
def verify(p):
 info=base.verify(p)
 if info.get('net4s2Inputs')!=inputs():raise ValueError('Changed NET-4S2 inputs: use a new profile directory')
 if info.get('net4s2Sites')!=['0x44e4f4','0x4c590c']:raise ValueError('Wrong NET-4S2 callsites')
 return info
if __name__=='__main__':
 parser=argparse.ArgumentParser();parser.add_argument('--source',type=Path);parser.add_argument('--output',type=Path);parser.add_argument('--verify',type=Path);a=parser.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  for part in [15,27,30,42]:
   name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
  info.update(net4s2Inputs=inputs(),net4s2Sites=['0x44e4f4','0x4c590c'],net4s2Scope='All-active HOST N=3..8 Summary33 / action4 EarlyQuit32 only')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
