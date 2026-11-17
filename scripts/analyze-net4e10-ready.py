#!/usr/bin/env python3
"""Verify real Ready ordering and native observation in retained atomic-init runs."""
from pathlib import Path
import json,sys
root=Path(sys.argv[1]);cases=json.loads((root/'results.json').read_text());assert cases and all(c['exit']==0 for c in cases)
if len(cases)!=1:assert len(cases)==33
summary={'cases':len(cases),'sdkProcesses':0,'sdkReady':0,'sdkCompletedInstallations':0,'pairedProcesses':0,'pairedReady':0,'lifecycles':[]}
for case in cases:
 folder=Path(case['trace']);wire=json.loads((root/case['name']/'timeline.json').read_text()) if case['family']!='paired' else None
 count=0;readyCount=0
 for file in sorted(folder.glob('matrix-*.json')):
  cap=json.loads(file.read_text())
  if not cap['armed']:continue
  count+=1;rows=cap['rows'];plain=[json.loads(s) for s in (folder/f"trace-{cap['pid']}.jsonl").read_text().splitlines()]
  messages=[r for r in plain if r['event']=='event' and r['type']=='message'];ready=[r for r in messages if r.get('op')==8]
  if case['family']=='paired':
   natives=[r for r in rows if r['event']=='receive-export-return'];assert len(natives)==len(ready)==1
   assert natives[0]['state']['ready']==1 and natives[0]['state']['dead']==0
   summary['pairedProcesses']+=1;summary['pairedReady']+=1;continue
  summary['sdkProcesses']+=1
  complete={};installed={};installs=0
  for r in rows:
   if r['event']=='install-begin' and r['type']=='message':complete[r['socket']]=False;installed[r['socket']]=set()
   if r['event']=='install-end':
    installed[r['socket']].add(r['type'])
    if r['type']=='open':assert installed[r['socket']]=={'message','close','error','open'};complete[r['socket']]=True;installs+=1
   if r['event']=='sdk-entry':assert complete.get(r['socket']),('event-before-setup-completed',case['name'],cap['pid'],r)
  calls=[r for r in rows if r['event']=='wasm-call' and r['type']=='message'];returns=[r for r in rows if r['event']=='wasm-return' and r['type']=='message']
  for i,e in enumerate(messages):
   if e.get('op')!=8:continue
   assert e['handler']=='function'
   installation=next(r for r in plain if r['event']=='install' and r['type']=='message' and r['id']==e['id']);assert installation['ms']<e['ms']
   assert i<len(calls) and i<len(returns)
   a,b=calls[i],returns[i];assert a['sequence']<b['sequence'] and a['socket']==a['eventSocket']==b['socket'];assert b['state']['ready']==1 and b['state']['dead']==0
   summary['lifecycles'].append({'case':case['name'],'pid':cap['pid'],'object':e['id'],'arrivedMs':e['ms'],'installedMs':installation['ms'],'nativeState':b['state']});readyCount+=1
  assert len(ready)==3,(case['name'],cap['pid'],len(ready))
  summary['sdkReady']+=len(ready);summary['sdkCompletedInstallations']+=installs
 assert count==(8 if case['family']=='paired' else case['n'])
 if wire:
  assert sum(r['direction']=='received' and r['op']==8 for r in wire['wire'])==readyCount
  logs='\n'.join(p.read_text() for p in (root/case['name']).glob('*.log'))
  assert logs.count('[net1-event] op=8 ')==logs.count('api=WSAStartup result=0')==readyCount
  assert logs.count('[net1-init] atomic-main-runtime')==readyCount
  assert logs.count('\nNET4D1-READY\n')==case['n']
summary['scope']='Real relay Ready; original SDK/callbacks; per-object order and native post-return samples, original C++ audits and consumer markers. Paired transport components are separately counted, not SDK-init tests.'
(root/'atomic-ready-coverage.json').write_text(json.dumps(summary,indent=2)+'\n')
print(json.dumps({k:v for k,v in summary.items() if k!='lifecycles'},indent=2))
