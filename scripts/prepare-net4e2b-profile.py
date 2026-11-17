#!/usr/bin/env python3
"""Separate Runtime8-only overlay, with temporary bounded native witnesses."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('loading_base',ROOT/'scripts/prepare-net4d5b-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
EXTRA={27:[0x4a6cdd,0x4a6b13,0x4a6af9,0x4a6ad8,0x4a6bd5,0x4a6bb2],30:[0x4c4dc4,0x4c4c37,0x4c588d,0x4c5892,0x4c59f0,0x4c59f5,0x4c58af,0x4c58b4,0x4c5a0c,0x4c5a11]}
def adapt(text,part):
 if 'net4e2b::' in text:raise ValueError('Already adapted')
 if part==27:
  assert text.count('net4d5b::admit(app,cpu,')==2
  text=text.replace('net4d5b::admit(app,cpu,','net4e2b::admit(app,cpu,').replace('net4d5b::checkpoint(app,cpu,','net4e2b::checkpoint(app,cpu,')
 if part==30:
  old='net1::BarrierCallScope net2i_scope(app,cpu,0x4c56c7,net1::barriers::CallKind::Runtime8);'
  assert text.count(old)==1;text=text.replace(old,'net4e2b::Scope net4e2b_scope(app,cpu,0x4c56c7);')
  text=text.replace('net4d5b::milestone(app,cpu,0x4c48d0);','net4e2b::milestone(app,cpu,0x4c48d0);')
 for pc in EXTRA.get(part,[]):
  anchor=f'    // {pc:08x} ';assert text.count(anchor)==1,hex(pc)
  # Existing NET-2 witnesses remain; our observation never changes their policy.
  text=text.replace(anchor,f'    net4e2b::checkpoint(app,cpu,0x{pc:x});\n'+anchor)
 return '#include "net4e2b/observe.h"\n'+text

def verify(path):
 info=base.verify(path)
 for key,file in [('net4e2bAdapter',Path(__file__)),('net4e2bPolicy',ROOT/'experiments/net4e2b/admission.h'),('net4e2bTrace',ROOT/'experiments/net4e2b/trace.h'),('net4e2bObserver',ROOT/'experiments/net4e2b/observe.h')]:
  if info.get(key)!=fingerprint(file):raise ValueError('Changed NET-4E2B profile; regenerate separately')
 if info.get('net4e2bCallsites')!=['0x4c56c7']:raise ValueError('Unexpected Runtime8 callsites')
 return info
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  for part in [27,30]:
   name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
  info.update(net4e2bAdapter=fingerprint(Path(__file__)),net4e2bPolicy=fingerprint(ROOT/'experiments/net4e2b/admission.h'),net4e2bTrace=fingerprint(ROOT/'experiments/net4e2b/trace.h'),net4e2bObserver=fingerprint(ROOT/'experiments/net4e2b/observe.h'),net4e2bCallsites=['0x4c56c7'],net4e2bScope='Experimental N>2 Runtime8 only; automated guards distinct from real Safari acceptance')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
