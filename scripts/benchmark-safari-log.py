#!/usr/bin/env python3
"""Replay the same captured game log in Safari; no game main or race is run."""
import argparse
import json
from pathlib import Path
import re
import time
from urllib.request import Request,urlopen


def request(path, body=None, method=None):
    req=Request('http://127.0.0.1:4444'+path,data=json.dumps(body).encode() if body is not None else None,
                headers={'Content-Type':'application/json'},method=method or ('POST' if body is not None else 'GET'))
    with urlopen(req,timeout=40) as r:return json.load(r)['value']


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path)
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args()
    original=json.loads(args.source.read_text())['log'].splitlines()
    lines=[re.sub(r'^\d{4}-\d\d-\d\dT\S+Z ','',s) for s in original]
    results=[]
    for mode in ['unbounded','batched']:
        session=request('/session',{'capabilities':{'alwaysMatch':{'browserName':'safari'}}})['sessionId']
        base='/session/'+session
        try:
            request(base+'/window/rect',{'x':100,'y':80,'width':1100,'height':900})
            request(base+'/url',{'url':'http://127.0.0.1:8001/nfs3hp.html?logView='+mode})
            handle=request(base+'/window');request(base+'/window',{'handle':handle})
            for _ in range(30):
                ready=request(base+'/execute/sync',{'script':"return !document.querySelector('#start').disabled && !document.hidden",'args':[]})
                if ready:break
                time.sleep(1)
            if not ready:raise RuntimeError('Visible ready runtime unavailable')
            script="""
              for (const text of arguments[0]) log(text);
              const elapsed=[];
              for(let i=0;i<3;i++) {log('Replay marker '+i);const t=performance.now();refreshLog();elapsed.push(performance.now()-t);}
              return {build:document.querySelector('#build').textContent,hidden:document.hidden,
                viewCharacters:document.querySelector('#log').value.length,rawMessages:logLines.length,refreshMs:elapsed};
            """
            result=request(base+'/execute/sync',{'script':script,'args':[lines]})
            result['mode']=mode;results.append(result)
        finally:request(base,method='DELETE')
    with args.output.open('x') as f:json.dump({'source':str(args.source),'replayMessages':len(lines),'results':results},f,indent=2)
    print(json.dumps(results,indent=2))


if __name__=='__main__':main()
