#!/usr/bin/env python3
"""Reversible CLIENT1-only overlay on the immutable NET-4E4 profile."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('host9_base',ROOT/'scripts/prepare-net4e4-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
EXTRA=[0x4c5a02,0x4c5a07]
def adapt(text,part):
 if 'net4e6::' in text:raise ValueError('Already adapted')
 if part==27:
  assert text.count('net4e4::pendingAdmission(app,cpu,')==2
  text=text.replace('net4e4::pendingAdmission(app,cpu,','net4e6::pendingAdmission(app,cpu,')
 if part==30:
  old='net1::BarrierCallScope net2i_scope(app,cpu,0x4c5a0c,net1::barriers::CallKind::Continue);'
  assert text.count(old)==1;text=text.replace(old,'net4e6::Scope net4e6_scope(app,cpu,0x4c5a0c);')
  for pc in EXTRA:
   anchor=f'    // {pc:08x} ';assert text.count(anchor)==1
   text=text.replace(anchor,f'    net4e6::checkpoint(app,cpu,0x{pc:x});\n'+anchor)
 text=text.replace('net4e4::checkpoint(app,cpu,','net4e6::checkpoint(app,cpu,')
 return '#include "net4e6/observe.h"\n'+text

def verify(path):
 info=base.verify(path)
 for key,file in [('net4e6Adapter',Path(__file__)),('net4e6Policy',ROOT/'experiments/net4e6/admission.h'),('net4e6Trace',ROOT/'experiments/net4e6/trace.h'),('net4e6Observer',ROOT/'experiments/net4e6/observe.h'),('net4e6Context',ROOT/'experiments/net4e6/context.h')]:
  if info.get(key)!=fingerprint(file):raise ValueError('Changed CLIENT1 overlay; regenerate separately')
 if info.get('net4e6Callsites')!=['0x4c5a0c']:raise ValueError('Unexpected CLIENT1 scope')
 return info
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  for part in [27,30]:
   name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
  info.update(net4e6Adapter=fingerprint(Path(__file__)),net4e6Policy=fingerprint(ROOT/'experiments/net4e6/admission.h'),net4e6Trace=fingerprint(ROOT/'experiments/net4e6/trace.h'),net4e6Observer=fingerprint(ROOT/'experiments/net4e6/observe.h'),net4e6Context=fingerprint(ROOT/'experiments/net4e6/context.h'),net4e6Callsites=['0x4c5a0c'],net4e6Scope='Experimental CLIENT1 N>2 only; HOST1 observation only')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
