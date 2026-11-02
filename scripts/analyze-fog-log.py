#!/usr/bin/env python3
"""Verify bounded fog captures using node search, independently of shader bit math.

No browser/game is executed. Missing tables are reported, never reconstructed
from endpoints or assumed densities. FNV-1a identifies full captured table bytes.
"""
import argparse
import bisect
import json
import math
from pathlib import Path
import re
import struct


def f32(value):
    return struct.unpack('<f',struct.pack('<f',value))[0]


def table_hash(values):
    result=2166136261
    for value in values:result=((result^value)*16777619)&0xffffffff
    return f'{result:08x}'


def expected(q,table):
    if not math.isfinite(q):raise ValueError('Non-finite reciprocal W')
    nodes=[(8-(i%4))/2**(3+i//4) for i in range(64)]
    if q>=nodes[0]:lo=hi=0;weight=0.
    elif q<=nodes[-1]:lo=hi=63;weight=0.
    else:
        lo=bisect.bisect_right([-n for n in nodes],-q)-1;hi=lo+1
        weight=(nodes[lo]-q)/(nodes[lo]-nodes[hi])
    factor=None if table is None else (table[lo]*(1-weight)+table[hi]*weight)/255
    return dict(q=q,W=1/q if q>0 else None,lo=lo,hi=hi,weight=weight,factor=factor)


def analyze(text):
    tables={};samples=[]
    for line in text.splitlines():
        if '[fog table]' in line:
            m=re.search(r'hash=([0-9a-f]{8}).*count=64 hex=([0-9a-f]{128})(?:\s|$)',line)
            if not m:raise ValueError('Incomplete or invalid full fog table record')
            key,hexbytes=m.groups();table=list(bytes.fromhex(hexbytes))
            if table_hash(table)!=key:raise ValueError('Fog table hash mismatch')
            if key in tables and tables[key]!=table:raise ValueError('Fog table hash collision')
            tables[key]=table
        elif '[fog sample]' in line:
            pairs=dict(re.findall(r'(\w+)=([^\s]+)',line))
            if not all(n in pairs for n in ('hash','mode','loaded','q','factorCPU','factorUniformCPU')):raise ValueError('Incomplete fog sample record')
            samples.append(pairs)
    rows=[]
    for sample in samples:
        mode=int(sample['mode']);loaded=int(sample['loaded']);key=sample['hash']
        level=int(sample.get('level','1'))
        if level not in range(5):raise ValueError('Invalid captured web fog level')
        if mode not in (0,2):raise ValueError('Unsupported captured fog mode')
        if mode==2 and not loaded:raise ValueError('Fogged draw without loaded table')
        table=tables.get(key);row=expected(f32(float(sample['q'])),table)
        original=row['factor']
        factor=0. if mode==0 or level==0 else original
        if factor is not None and level>=2:
            factor=1. if factor==1 else -math.expm1(((2 if level==2 else 3 if level==3 else 5) if sample.get('formulaVersion') in ('2','3') else (1.5 if level==2 else 2))*math.log1p(-factor))
        implemented=float(sample['factorCPU']);uniform=float(sample['factorUniformCPU'])
        if factor is not None and max(abs(implemented-factor),abs(uniform-factor))>2e-6:raise ValueError('CPU/uniform fog factor differs from independent node search')
        rows.append(dict(row,hash=key,mode=mode,level=level,originalFactor=original,factor=factor,implemented=implemented,
                         uniformPrediction=uniform,status='verified' if factor is not None else 'missing-full-table'))
    return dict(tables=tables,samples=rows,caveat='CPU and submitted-uniform predictions only; no GPU readback or original-renderer visual equivalence.')


def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('log',type=Path)
    a=p.parse_args();report=analyze(a.log.read_text(errors='replace'))
    # The previous manual log gives q, but contains no full table. Report only
    # intervals for those values when no complete capture was available.
    if not report['samples']:
        report['reportedQWithoutTable']=[expected(q,None) for q in (.000771214,.000771212,.000691209)]
        report['status']='No complete new-style samples: actual factors remain unknown.'
    print(json.dumps(report,indent=2,allow_nan=False))


if __name__=='__main__':main()
