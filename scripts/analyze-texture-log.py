#!/usr/bin/env python3
"""Check bounded upload evidence and uncapped aggregate write counters, no game."""
import argparse
import json
from pathlib import Path
import re


def overlaps(a,b):
    x,y,w=a;u,v,z=b
    return x<u+z and u<x+w and y<v+z and v<y+w


def analyze(text):
    tiles={};uploads=[];windows=[];lifetime=[];states=[]
    for line in text.splitlines():
        if '[texture upload]' in line:
            d=dict(re.findall(r'(\w+)=([^\s]+)',line))
            renderer=int(d['renderer']);token=int(d['address'],0)
            tile=(*map(int,d['tile'].split(',')),int(d['size']))
            known=tiles.setdefault(renderer,{})
            # Existing logs are capped. Missing prior tiles/binds prevent a
            # proof covering every queued draw; these are known intersections.
            intersections=[hex(k) for k,v in known.items() if k!=token and overlaps(tile,v)]
            uploads.append({'time':line.split()[0],'renderer':renderer,'epoch':int(d['epoch']),
                'address':hex(token),'tile':tile,'pendingVertices':int(d['queuedVertices']),
                'replaced':int(d['replaced']),'knownOtherTileIntersections':intersections})
            known[token]=tile
        elif '[texture lifetime]' in line:lifetime.append(line)
        elif '[glide requested]' in line and ('state=clamp ' in line or 'state=mipmap ' in line):states.append(line)
        elif '[perf] ' in line:
            d=json.loads(line.split('[perf] ',1)[1]);c=d['cxx'];m=c['metrics'];methods=d['webglMethods']
            windows.append({'end':line.split()[0],'wallMs':d['wallMs'],
                'uploadCalls':m.get('textureUpload',{}).get('n'),
                'texSubImage2D':methods.get('texSubImage2D',0),
                'glideFrames':c['counters'].get('glideFrames',0)})
    return {'uploads':uploads,'lifetimeRecords':lifetime,'requestedStates':states,'windows':windows,
        'limits':'Known logged rectangles only. Pending vertex count is not overlap. Zero independent upload/write counters exclude a new atlas write during that complete interval, not earlier corruption. No event time or object identity is inferred from screenshots.'}


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('log',type=Path)
    args=p.parse_args();print(json.dumps(analyze(args.log.read_text(errors='replace')),indent=2))
