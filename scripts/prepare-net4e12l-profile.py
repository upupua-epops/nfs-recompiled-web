#!/usr/bin/env python3
"""Version the HOST Runtime8 N3 completed-retirement alternative; never rewrite previous profiles."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('runtime8_base',ROOT/'scripts/prepare-net4e12j-profile.py');base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
# Runtime8 source version captured in NET-4E12J/K. These substitutions are
# explicit: no old preview/manifest is mutated to pretend it used the new policy.
OLD={'net4e2bPolicy':'058e4ccdd4e93d9a21cefd28f49e1a26d6637a922ed9a8298007fb721f172f76'}
def inputs():return {'net4e12lAdapter':fingerprint(Path(__file__)),'net4e12lPredicate':fingerprint(ROOT/'experiments/net4e12l/predicate.h')}
def verify(path):
 info=base.verify(path)
 for k,v in inputs().items():
  if info.get(k)!=v:raise ValueError('Changed Runtime8 retirement/profile; create a new output')
 if info.get('net4e12lScope')!='HOST Runtime8 only; N3 one native gate1/status0 noncurrent peer':raise ValueError('Unexpected scope')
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
  info.update(inputs(),net4e2bPolicy=fingerprint(ROOT/'experiments/net4e2b/admission.h'),net4e12cObserver=fingerprint(ROOT/'experiments/net4e12c/observe.h'),net4e12lPriorPolicySHA256=OLD,net4e12lScope='HOST Runtime8 only; N3 one native gate1/status0 noncurrent peer')
  (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
