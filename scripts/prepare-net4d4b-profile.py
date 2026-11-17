#!/usr/bin/env python3
"""Separate, reproducible Loading15/16 overlay on the accepted NET-4D3 profile."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('readiness',ROOT/'scripts/prepare-net4d3-profile.py')
base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
def adapt(text,part):
 if 'net4d4b::' in text:raise ValueError('Already adapted')
 if part==25:
  for pc in [0x49bb07,0x49bb83]:
   old=f'net1::BarrierCallScope net2i_scope(app,cpu,0x{pc:x});';assert text.count(old)==1
   text=text.replace(old,f'net4d4b::Scope net4d4b_scope(app,cpu,0x{pc:x});')
 if part==27:
  assert text.count('net4d3::admit(app,cpu,')==2
  text=text.replace('net4d3::admit(app,cpu,','net4d4b::admit(app,cpu,')
  text=text.replace('net4d3::checkpoint(app,cpu,','net4d4b::checkpoint(app,cpu,')
 return '#include "net4d4b/admission.h"\n'+text
def verify(path):
 info=base.verify(path)
 if info.get('net4d4bAdapter')!=fingerprint(Path(__file__)) or info.get('net4d4bPolicy')!=fingerprint(ROOT/'experiments/net4d4b/admission.h'):raise ValueError('Changed Loading15/16 profile; regenerate separately')
 if info.get('net4d4bPhases')!=[15,16] or info.get('net4d4bCallsites')!=['0x49bb07','0x49bb83']:raise ValueError('Changed Loading scope')
 return info
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  for part in [25,27]:
   name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
  info.update(net4d4bAdapter=fingerprint(Path(__file__)),net4d4bPolicy=fingerprint(ROOT/'experiments/net4d4b/admission.h'),net4d4bPhases=[15,16],net4d4bCallsites=['0x49bb07','0x49bb83'])
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
