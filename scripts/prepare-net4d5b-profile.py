#!/usr/bin/env python3
"""Reproducible opt-in ten-callsite Loading overlay; native instructions unchanged."""
import argparse,importlib.util,json,re,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('loading_baseline',ROOT/'scripts/prepare-net4d4b-profile.py')
base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
SITES={21:[0x474cae],25:[0x49bb07,0x49bb83,0x49bc3b,0x49bc5c,0x49acea],30:[0x4c5f05,0x4c5f9e,0x4c6429,0x4c64c8]}
MILESTONES={21:[0x474ca0,0x474cb3],25:[0x49bab0,0x49bb8b,0x49bc70,0x49b800,0x49b9b0,0x49b540,0x49b5f0,0x49acd0,0x49acef],26:[0x4a3690],30:[0x4c5e80,0x4c6080,0x4c5fa3,0x4c63c0,0x4c63f0,0x4c64d3,0x4c4e40,0x4c48d0]}
PARTS=[21,25,26,27,30]
def adapt(text,part):
 if 'net4d5b::' in text:raise ValueError('Already adapted')
 for pc in SITES.get(part,[]):
  old=f'net4d4b::Scope net4d4b_scope(app,cpu,0x{pc:x});' if pc in [0x49bb07,0x49bb83] else f'net1::BarrierCallScope net2i_scope(app,cpu,0x{pc:x});'
  if text.count(old)!=1:raise ValueError(f'Unverified CALL wrapper {pc:x}')
  text=text.replace(old,f'net4d5b::Scope net4d5b_scope(app,cpu,0x{pc:x});')
 if part==27:
  assert text.count('net4d4b::admit(app,cpu,')==2
  text=text.replace('net4d4b::admit(app,cpu,','net4d5b::admit(app,cpu,').replace('net4d4b::checkpoint(app,cpu,','net4d5b::checkpoint(app,cpu,')
 for pc in MILESTONES.get(part,[]):
  anchor=f'    // {pc:08x} ';assert text.count(anchor)==(2 if pc==0x4a3690 else 1),hex(pc)
  text=text.replace(anchor,f'    net4d5b::milestone(app,cpu,0x{pc:x});\n'+anchor)
 return '#include "net4d5b/milestones.h"\n'+text

def verify(path):
 info=base.verify(path)
 for key,file in [('net4d5bAdapter',Path(__file__)),('net4d5bPolicy',ROOT/'experiments/net4d5b/admission.h'),('net4d5bMilestones',ROOT/'experiments/net4d5b/milestones.h')]:
  if info.get(key)!=fingerprint(file):raise ValueError('Changed grouped Loading profile; regenerate separately')
 if info.get('net4d5bCallsites')!=[hex(pc) for part in SITES.values() for pc in part]:raise ValueError('Changed Loading callsite set')
 return info
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  for part in PARTS:
   name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
  info.update(net4d5bAdapter=fingerprint(Path(__file__)),net4d5bPolicy=fingerprint(ROOT/'experiments/net4d5b/admission.h'),net4d5bMilestones=fingerprint(ROOT/'experiments/net4d5b/milestones.h'),net4d5bCallsites=[hex(pc) for part in SITES.values() for pc in part],net4d5bScope='Ten authenticated Loading sites only; independent Node component validation; Safari pending')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
