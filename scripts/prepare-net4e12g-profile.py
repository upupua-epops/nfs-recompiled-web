#!/usr/bin/env python3
"""Version a new HOST1-only policy manifest; never rewrite previous profiles."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('host9_base',ROOT/'scripts/prepare-net4e12e-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
# Source versions captured in NET-4E12E/F. These substitutions are
# explicit: no old preview/manifest is mutated to pretend it used the new policy.
OLD={'net4e8Policy': '4def6034a653833d19b336da9fad4cd35d25d5de59b235c563c5217e1333b4ce', 'net4e12cObserver': 'dbc930567bc3f147865af65196cc0b2edff134e323b851032b5c6dc7f40becf6'}
def inputs():return {'net4e12gAdapter':fingerprint(Path(__file__)),'net4e12gPredicate':fingerprint(ROOT/'experiments/net4e12g/predicate.h')}
def verify(path):
 info=base.verify(path)
 for k,v in inputs().items():
  if info.get(k)!=v:raise ValueError('Changed HOST1-only predicate/profile; create a new output')
 if info.get('net4e12gScope')!='HOST1 only; N3 one native gate1/status0 noncurrent peer':raise ValueError('Unexpected scope')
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
  info.update(inputs(),net4e8Policy=fingerprint(ROOT/'experiments/net4e8/admission.h'),net4e12cObserver=fingerprint(ROOT/'experiments/net4e12c/observe.h'),net4e12gPriorPolicySHA256=OLD,net4e12gScope='HOST1 only; N3 one native gate1/status0 noncurrent peer')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
