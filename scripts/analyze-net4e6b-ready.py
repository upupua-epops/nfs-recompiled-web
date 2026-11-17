#!/usr/bin/env python3
"""Correlate every preserved bootstrap by PID, socket object/generation and sequence."""
from pathlib import Path
from collections import Counter
import json,sys
root=Path(sys.argv[1]);results=json.loads((root/'results.json').read_text())
summary={'trials':len(results),'outcomes':{},'processes':0,'ready':0,'cppReady':0,'jsDrops':0,'cppDrops':0,'cppIncomplete':0,'guardRejections':0,'failures':[],'coverageErrors':[],'failedPaths':[]}
chronology=[];waits=Counter();table=[]
for index,result in enumerate(results,1):
 variant=result['variant'];summary['outcomes'].setdefault(variant,{'pass':0,'fail':0});summary['outcomes'][variant]['pass' if result['pass'] else 'fail']+=1
 folder=root/(str(index).zfill(2)+'-'+variant);assert result['nativeCommands']==0
 table.append({'trial':index,'variant':variant,'pass':result['pass'],'readyProcesses':sum(p['ready'] for p in result['peers'])})
 if not result['pass']:summary['failures'].append({'trial':index,'failure':result['failure']})
 for peer in result['peers']:
  pid=peer['pid'];summary['processes']+=1
  cap=folder/('capture-'+str(pid)+'.json');evfile=folder/('trace-'+str(pid)+'.jsonl')
  if not cap.exists() or not evfile.exists():summary['coverageErrors'].append({'pid':pid,'error':'missing capture file'});continue
  c=json.loads(cap.read_text());js=c['js'];independent=[json.loads(s) for s in evfile.read_text().splitlines()]
  assert c['pid']==pid and c['armed']
  assert js[0]['event']=='preload-armed' and next(e for e in js if e['event']=='runtime-before-bootstrap')['cppActive']==(variant=='cpp')
  assert [r['seq'] for r in js]==list(range(1,len(js)+1))
  summary['jsDrops']+=c['jsDropped']
  ready=[e for e in independent if e['event']=='event' and e['type']=='message' and e.get('op')==8]
  summary['ready']+=len(ready)
  calls=[e for e in js if e['event']=='wasm-call' and e['type']=='message']
  returns=[e for e in js if e['event']=='wasm-return' and e['type']=='message']
  raw=[e for e in peer['wire'] if e['direction']=='received' and e['op']==8]
  if not result['pass']:
   # A failing process is not required to have two Ready messages or a return.
   # Keep every partial boundary; absence is evidence, never a fabricated step.
   cp=c['cpp'];native=cp['records'] if cp else []
   summary['failedPaths'].append({'trial':index,'pid':pid,'instance':peer['name'],'harnessReady':peer['ready'],
    'readyEvents':ready,'sdkCalls':calls,'sdkReturns':returns,'wireReady':raw,
    'native':native,'exit':peer['exit'],'uncaught':[e for e in js if e['event']=='uncaught-exception']})
   if cp:
    summary['cppDrops']+=cp['dropped'];summary['cppIncomplete']+=len(cp['incomplete'])
    summary['cppReady']+=sum(e['event']==22 for e in native)
   continue
  assert len(ready)==len(calls)==len(returns)==len(raw)==2
  for generation,(arrival,call,returned) in enumerate(zip(ready,calls,returns),1):
   installation=next(e for e in independent if e['event']=='install' and e['id']==arrival['id'] and e['type']=='message')
   assert installation['handler']==arrival['handler']=='function' and installation['ms']<=arrival['ms']
   assert call['eventSocket']==call['socket']==returned['socket'] and call['seq']<returned['seq']
   record={'trial':index,'variant':variant,'instance':peer['name'],'pid':pid,'machine':None,'generation':generation,'webSocketObject':arrival['id'],
    'jsEventMs':arrival['ms'],'jsHandlerInstalledMs':installation['ms'],'sdkCallMs':call['ms'],'sdkReturnMs':returned['ms'],'callbackTableIndex':call['callbackFunc'],'native':None}
   if c['cpp']:
    cp=c['cpp'];rows=cp['records'];g=[r for r in rows if r['generation']==generation]
    by=lambda event:[e for e in g if e['event']==event]
    assert all(by(e) for e in [6,7,8,11,12,13,14,15,16,17,18,20,21,22])
    assert len(by(16))==len(by(17))==len(by(18))==len(by(20))==len(by(21))==len(by(22))==len(by(11))==1
    for ev in (13,14,17,18):summary['guardRejections']+=sum(e['a']==0 for e in by(ev))
    assert by(18)[0]['b']==0 and by(18)[0]['c']==24 and by(18)[0]['d']==8
    assert by(17)[0]['eventSocket']==by(17)[0]['currentSocket']
    publication=by(22)[0];assert publication['a']==1 and publication['b']==0
    observed=[e for e in by(8) if e['a']==1];assert len(observed)==1
    observed=observed[0];assert observed['seq']>publication['seq'] and observed['c']==publication['c']
    assert by(16)[0]['seq']<by(17)[0]['seq']<by(18)[0]['seq']<by(20)[0]['seq']<publication['seq']<by(21)[0]['seq']
    assert all(e['b']==0 for e in by(7)) # Actual SDK setter return0, no success override.
    record['native']={'messageEntry':by(16)[0],'socketGuard':by(17)[0],'decodeGuard':by(18)[0],'publication':publication,'observed':observed,'success':by(11)[0]}
    summary['cppReady']+=1
   chronology.append(record)
  if c['cpp']:
   cp=c['cpp'];summary['cppDrops']+=cp['dropped'];summary['cppIncomplete']+=len(cp['incomplete'])
   assert [e['seq'] for e in cp['records']]==list(range(1,len(cp['records'])+1))
   assert Counter(e['event'] for e in cp['records'])[33]==1
   assert not any(e['event'] in (9,10,19,23,24) for e in cp['records'])
   for e in cp['records']:
    if e['event'] in (2,3,4):assert e['a']==1
    if e['event'] in (28,29,30,31,32):waits[e['event']]+=1
   assert not any(e['c'] for e in cp['records'] if e['event']==1)
   assert not any(e['a'] for e in cp['records'] if e['event']==32)
  assert js[-1]['event']=='exit' and peer['exit']['code']==js[-1]['code']==143
summary['waitEvents']=dict(waits);summary['table']=table
summary['decision']=('Failure retained; inspect partial boundaries; NET-4E6 remains unpublished.' if summary['failures'] else 'No failing run captured; original cause remains unknown; NET-4E6 remains unpublished.')
(root/'summary.json').write_text(json.dumps(summary,indent=2)+'\n')
(root/'chronology.json').write_text(json.dumps(chronology,indent=2)+'\n')
print(json.dumps({k:v for k,v in summary.items() if k!='table'},indent=2))
assert not any(summary[k] for k in ['jsDrops','cppDrops','cppIncomplete','guardRejections','coverageErrors'])
