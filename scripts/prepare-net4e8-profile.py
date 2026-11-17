#!/usr/bin/env python3
"""Reversible HOST1-only overlay on the immutable NET-4E6 profile."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('client1_base',ROOT/'scripts/prepare-net4e6-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
EXTRA=[0x4c58a5,0x4c58aa]
def adapt(text,part):
 if 'net4e8::' in text:raise ValueError('Already adapted')
 if part==27:
  assert text.count('net4e6::pendingAdmission(app,cpu,')==2
  text=text.replace('net4e6::pendingAdmission(app,cpu,','net4e8::pendingAdmission(app,cpu,')
 if part==30:
  old='net1::BarrierCallScope net2i_scope(app,cpu,0x4c58af,net1::barriers::CallKind::Continue);'
  assert text.count(old)==1;text=text.replace(old,'net4e8::Scope net4e8_scope(app,cpu,0x4c58af);')
  for pc in EXTRA:
   anchor=f'    // {pc:08x} ';assert text.count(anchor)==1
   text=text.replace(anchor,f'    net4e8::checkpoint(app,cpu,0x{pc:x});\n'+anchor)
 text=text.replace('net4e6::checkpoint(app,cpu,','net4e8::checkpoint(app,cpu,')
 return '#include "net4e8/observe.h"\n'+text

def verify(path):
 info=base.verify(path)
 for key,file in [('net4e8Adapter',Path(__file__)),('net4e8Policy',ROOT/'experiments/net4e8/admission.h'),('net4e8Trace',ROOT/'experiments/net4e8/trace.h'),('net4e8Observer',ROOT/'experiments/net4e8/observe.h'),('net4e8Context',ROOT/'experiments/net4e8/context.h')]:
  if info.get(key)!=fingerprint(file):raise ValueError('Changed HOST1 overlay; regenerate separately')
 if info.get('net4e8Callsites')!=['0x4c58af']:raise ValueError('Unexpected HOST1 scope')
 return info
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  for part in [27,30]:
   name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
  info.update(net4e8Adapter=fingerprint(Path(__file__)),net4e8Policy=fingerprint(ROOT/'experiments/net4e8/admission.h'),net4e8Trace=fingerprint(ROOT/'experiments/net4e8/trace.h'),net4e8Observer=fingerprint(ROOT/'experiments/net4e8/observe.h'),net4e8Context=fingerprint(ROOT/'experiments/net4e8/context.h'),net4e8Callsites=['0x4c58af'],net4e8Scope='Experimental HOST1 N>2 only; previous policies unchanged')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
