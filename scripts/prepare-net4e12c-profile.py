#!/usr/bin/env python3
"""Passive HOST9 diagnostics on the unchanged HOST11/HOST1 policy profile."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('host11_base',ROOT/'scripts/prepare-net4e13b-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
PREFIX='#include "net4e12c/observe.h"\n'
ANCHOR='    // 004a6390 '
HOOK='    net4e12c::checkpoint(app,cpu,0x4a6390);\n'
def adapt(text,part):
 if 'net4e12c::' in text:raise ValueError('Already adapted')
 if part==27:
  assert text.count('net4e13b::pendingAdmission(app,cpu,')==2
  assert text.count(ANCHOR)==1
  text=text.replace(ANCHOR,HOOK+ANCHOR).replace('net4e13b::pendingAdmission(app,cpu,','net4e12c::pendingAdmission(app,cpu,')
 return PREFIX+text.replace('net4e13b::checkpoint(app,cpu,','net4e12c::checkpoint(app,cpu,')
def inputs():return {'net4e12cAdapter':fingerprint(Path(__file__)),'net4e12cObserver':fingerprint(ROOT/'experiments/net4e12c/observe.h')}
def verify(path):
 info=base.verify(path)
 for k,v in inputs().items():
  if info.get(k)!=v:raise ValueError('Changed passive diagnostics; generate separate profile')
 return info
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  for part in [27,30]:
   name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
  info.update(inputs(),net4e12cScope='Diagnostic-only; unchanged HOST9/HOST1 and all admissions')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
