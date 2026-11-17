#!/usr/bin/env python3
"""Version a new HOST9-only policy manifest; never rewrite previous profiles."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('diagnostic_base',ROOT/'scripts/prepare-net4e12c-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
# Source versions actually captured in NET-4E12C/D. These substitutions are
# explicit: no old preview/manifest is mutated to pretend it used the new policy.
OLD={'net4e4Policy':'6e08b92188bd3fbe3261773b7cbe30a200276400c5cc8c3d7f26b60caf462bbc','net4e12cObserver':'a27bfbd49fb6dfa4e5e1845b3696bbdaa4c32d1f9f46cd0880a374ea055acbc0'}
def inputs():return {'net4e12eAdapter':fingerprint(Path(__file__)),'net4e12ePredicate':fingerprint(ROOT/'experiments/net4e12e/predicate.h')}
def verify(path):
 info=base.verify(path)
 for k,v in inputs().items():
  if info.get(k)!=v:raise ValueError('Changed HOST9-only predicate/profile; create a new output')
 if info.get('net4e12eScope')!='HOST9 only; N3 one native gate1/status0 noncurrent peer':raise ValueError('Unexpected scope')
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
  info.update(inputs(),net4e4Policy=fingerprint(ROOT/'experiments/net4e4/admission.h'),net4e12cObserver=fingerprint(ROOT/'experiments/net4e12c/observe.h'),net4e12ePriorPolicySHA256=OLD,net4e12eScope='HOST9 only; N3 one native gate1/status0 noncurrent peer')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
