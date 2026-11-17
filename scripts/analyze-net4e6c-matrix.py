#!/usr/bin/env python3
"""Check all original cases and correlate real Ready with native publication."""
from pathlib import Path
import json,sys
root=Path(sys.argv[1]);results=json.loads((root/'results.json').read_text())
assert len(results)==33 and all(r['exit']==0 for r in results)
summary={'cases':33,'processes':0,'readyJS':0,'readyNativePublished':0,'lateTraceDrops':0,'lifecycles':[]}
for case in results:
 trace=Path(case['trace']);count=0;case_ready=0
 for file in sorted(trace.glob('matrix-*.json')):
  capture=json.loads(file.read_text())
  if not capture['armed']:continue # Controller process never loads a guest VM.
  count+=1;summary['processes']+=1;summary['lateTraceDrops']+=capture['dropped']
  observer=trace/('trace-'+str(capture['pid'])+'.jsonl');assert observer.exists()
  observed=[json.loads(s) for s in observer.read_text().splitlines()]
  messages=[e for e in observed if e['event']=='event' and e['type']=='message']
  calls=[e for e in capture['rows'] if e['event']=='wasm-call' and e['type']=='message']
  returns=[e for e in capture['rows'] if e['event']=='wasm-return' and e['type']=='message']
  paired=[e for e in capture['rows'] if e['event']=='receive-export-return']
  for i,event in enumerate(messages):
   if event.get('op')!=8:continue
   installation=next(e for e in observed if e['event']=='install' and e['type']=='message' and e['id']==event['id'])
   assert installation['handler']==event['handler']=='function' and installation['ms']<=event['ms']
   if case['family']=='paired':
    assert len(paired)==1;native=paired[0]
   else:
    assert i<len(calls) and i<len(returns),(case['name'],capture['pid'],'missing Ready SDK boundary')
    native=returns[i];assert calls[i]['sequence']<native['sequence']
    assert calls[i]['socket']==calls[i]['eventSocket']==native['socket']
   assert native['state']['ready']==1 and native['state']['dead']==0,(case['name'],capture['pid'],native)
   summary['readyJS']+=1;summary['readyNativePublished']+=1;case_ready+=1
   summary['lifecycles'].append({'case':case['name'],'pid':capture['pid'],'object':event['id'],'arrivalMs':event['ms'],'nativeReturnMs':native['ms'],'state':native['state']})
  expected=1 if case['family']=='paired' else 3
  assert sum(e.get('op')==8 for e in messages)==expected,(case['name'],capture['pid'],'Ready coverage')
 assert count==(8 if case['family']=='paired' else case['n']),(case['name'],count)
 if case['family']!='paired':
  folder=root/case['name'];timeline=json.loads((folder/'timeline.json').read_text())
  real_ready=[e for e in timeline['wire'] if e['direction']=='received' and e['op']==8]
  assert len(real_ready)==case_ready
  logs='\n'.join(p.read_text() for p in folder.glob('*.log'))
  assert logs.count('[net1-event] op=8 ')==case_ready
  assert logs.count('api=WSAStartup result=0')==case_ready
  assert logs.count('\nNET4D1-READY\n')==case['n']
summary['scope']='33 unchanged-binary cases; original Ready decoder/receive verified by WAT; unlocked native flag samples after actual return plus existing C++ audits/consumer milestones. Later trace caps do not truncate any Ready.'
(root/'ready-coverage.json').write_text(json.dumps(summary,indent=2)+'\n')
print(json.dumps({k:v for k,v in summary.items() if k!='lifecycles'},indent=2))
