#!/usr/bin/env python3
"""Reversible HOST9-only overlay on the immutable NET-4E2B profile."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('runtime8_base',ROOT/'scripts/prepare-net4e2b-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
def adapt(text,part):
 if 'net4e4::' in text:raise ValueError('Already adapted')
 if part==27:
  assert text.count('net4e2b::admit(app,cpu,')==2
  text=text.replace('net4e2b::admit(app,cpu,','net4e4::pendingAdmission(app,cpu,')
 if part==30:
  old='net1::BarrierCallScope net2i_scope(app,cpu,0x4c588d,net1::barriers::CallKind::Continue);'
  assert text.count(old)==1;text=text.replace(old,'net4e4::Scope net4e4_scope(app,cpu,0x4c588d);')
  text=text.replace('net4e2b::milestone(app,cpu,','net4e4::milestone(app,cpu,')
 text=text.replace('net4e2b::checkpoint(app,cpu,','net4e4::checkpoint(app,cpu,')
 return '#include "net4e4/observe.h"\n'+text

def verify(path):
 info=base.verify(path)
 for key,file in [('net4e4Adapter',Path(__file__)),('net4e4Policy',ROOT/'experiments/net4e4/admission.h'),('net4e4Trace',ROOT/'experiments/net4e4/trace.h'),('net4e4Observer',ROOT/'experiments/net4e4/observe.h')]:
  if info.get(key)!=fingerprint(file):raise ValueError('Changed HOST9 overlay; regenerate separately')
 if info.get('net4e4Callsites')!=['0x4c588d']:raise ValueError('Unexpected HOST9 scope')
 return info
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  for part in [27,30]:
   name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
  info.update(net4e4Adapter=fingerprint(Path(__file__)),net4e4Policy=fingerprint(ROOT/'experiments/net4e4/admission.h'),net4e4Trace=fingerprint(ROOT/'experiments/net4e4/trace.h'),net4e4Observer=fingerprint(ROOT/'experiments/net4e4/observe.h'),net4e4Callsites=['0x4c588d'],net4e4Scope='Experimental HOST9 N>2 only; phase1 observation only')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
