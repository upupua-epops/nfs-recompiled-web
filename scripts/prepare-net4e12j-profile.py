#!/usr/bin/env python3
"""Version passive Runtime8 diagnostics on the unchanged HOST1/HOST9 baseline; never rewrite previous profiles."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('host1_base',ROOT/'scripts/prepare-net4e12g-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
# Source versions captured in NET-4E12E/F. These substitutions are
# explicit: no old preview/manifest is mutated to pretend it used the new policy.
OLD={'net4e2bPolicy': '4b88d6173d7b7fc0ffe9cd4498db71b41da0e8b6f95572ef069bb9981643ee29', 'net4e12cObserver': 'be89fa3a89ea676cf7c3dbc0e8a35ec02b71a0cd0016ff6468a015cf6e114f2a'}
def inputs():
 app=ROOT/'build/glide3-graphics-defaults-profile-v1/nfs3hp.cpp'
 text=app.read_text()
 if '{ s__dataSegment, 0x536000, 226816 }' not in text or '{ nullptr, 0x56e000, 4919296 }' not in text:raise ValueError('Unproven static mapping; no diagnostics build')
 return {'net4e12jStaticApplication':fingerprint(app),'net4e12jAdapter':fingerprint(Path(__file__)),'net4e12jState':fingerprint(ROOT/'experiments/net4e12j/state.h'),'net4e12jObserver':fingerprint(ROOT/'experiments/net4e12j/observe.h')}
def verify(path):
 info=base.verify(path)
 for k,v in inputs().items():
  if info.get(k)!=v:raise ValueError('Changed passive Runtime8 diagnostics/profile; create a new output')
 if info.get('net4e12jScope')!='Passive HOST Runtime8 connection rejection only; all decisions unchanged':raise ValueError('Unexpected scope')
 return info
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
 if a.verify:verify(a.verify)
 else:
  info=json.loads((a.source/'evidence.json').read_text())
  for key,sha in OLD.items():
   if info[key]['sha256']!=sha:raise ValueError('Not the audited source policy: '+key)
  for name,data in info['files'].items():
   if fingerprint(a.source/name)!=data:raise ValueError('Changed original translation: '+name)
  out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
  info.update(inputs(),net4e2bPolicy=fingerprint(ROOT/'experiments/net4e2b/admission.h'),net4e12cObserver=fingerprint(ROOT/'experiments/net4e12c/observe.h'),net4e12jPriorPolicySHA256=OLD,net4e12jScope='Passive HOST Runtime8 connection rejection only; all decisions unchanged')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
