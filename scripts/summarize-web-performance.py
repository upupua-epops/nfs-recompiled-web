#!/usr/bin/env python3
"""Summarize real browser aggregate snapshots; CPU scopes overlap, not a frame budget."""
import argparse
import json
from pathlib import Path


def summarize(path, phase=None):
    state = json.loads(path.read_text())
    samples = state.get('performance', [])
    if phase:samples=[s for s in samples if s['phase']==phase]
    if not samples:
        raise ValueError(f'No performance snapshots in {path}')
    metrics, counters, browser, methods = {}, {}, {}, {}
    wall = 0
    windows = []
    for s in samples:
        wall += s['wallMs']
        c = s['cxx']
        for target, values in ((counters, c['counters']), (browser, s['browser']), (methods, s['webglMethods'])):
            for key, value in values.items():
                if 'Max' in key:
                    target[key] = max(target.get(key, 0), value)
                else:
                    target[key] = target.get(key, 0) + value
        for key, value in c['metrics'].items():
            m = metrics.setdefault(key, {'n': 0, 'totalMs': 0, 'maxMs': 0, 'hist': [0]*65})
            m['n'] += value['n']; m['totalMs'] += value['totalMs']
            m['maxMs'] = max(m['maxMs'], value['maxMs'])
            m['hist'] = [a+b for a,b in zip(m['hist'], value['hist'])]
        frames=c['counters']['softwareFrames']+c['counters']['glideFrames']
        windows.append({'phase': s['phase'], 'visibility': s['visibility'], 'audio': s['audioState'],
                        'wallMs': round(s['wallMs'], 1), 'frames':frames,
                        'fps':round(frames*1000/s['wallMs'],2),
                        'logUiMs':round(s['browser'].get('logUiMs',0),1),
                        'proxyWaitMs':c['metrics']['proxyWait']['totalMs'],
                        'timerVmLateMaxMs':c['metrics']['timerVmLate']['maxMs']})
    def percentile(m, p):
        target=sum(m['hist'])*p; acc=0
        if not target:return None
        for i,n in enumerate(m['hist']):
            acc+=n
            if acc>=target:return '>128' if i==64 else (i+1)*2
    for m in metrics.values():
        m['meanMs']=round(m['totalMs']/m['n'],3) if m['n'] else None
        m['p50UpperMs']=percentile(m,.5);m['p95UpperMs']=percentile(m,.95)
    return {'source':str(path),'build':samples[0]['build'],'wallMs':wall,
            'counters':counters,'browser':browser,'webglMethods':methods,'metrics':metrics,'windows':windows}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('files',type=Path,nargs='+')
    parser.add_argument('--output',type=Path)
    parser.add_argument('--phase',choices=['intro','menu','race'])
    args=parser.parse_args()
    result=[summarize(p,args.phase) for p in args.files]
    if args.output:args.output.write_text(json.dumps(result,indent=2)+'\n')
    for r in result:
        print(r['build'],r['source'])
        print('seconds',round(r['wallMs']/1000,2),'counters',r['counters'])
        print('browser',r['browser'])
        for name in ['softwareFrame','glideFrame','present','pacing','softwareUpload','vmWait','vmHold','timerVmLate','timerInterval','fileRead','audioFeed','proxyWait']:
            print(name,{k:v for k,v in r['metrics'][name].items() if k!='hist'})
        print('windows',r['windows'])


if __name__=='__main__':main()
