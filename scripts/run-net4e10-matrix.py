#!/usr/bin/env python3
"""Original 33 scenarios with separately rebuilt atomic-init executables; no reruns."""
from pathlib import Path
import sys,json
ROOT=Path(__file__).resolve().parents[1]
assert len(sys.argv) in (3,4),'output, build-mapping, optional --target'
mapping=json.loads(Path(sys.argv[2]).read_text());target=len(sys.argv)==4 and sys.argv[3]=='--target'
source=(ROOT/'scripts/run-net4e6c-matrix.py').read_text()
anchor='assert len(cases)==33\n';assert source.count(anchor)==1
replacement='''assert len(cases)==33
if atomic_target:cases=[c for c in cases if c['name']=='baseline-n8-C']
for case in cases:
 original=str((ROOT/case['binary']).resolve());candidate=atomic_mapping[original]
 case['originalExecutable']=original
 case['originalJS_SHA256']=candidate['originalJS'];case['originalWASM_SHA256']=candidate['originalWASM']
 case['binary']=candidate['binary'];case['command'][2]=candidate['binary']
 case['profile']+='; rebuilt atomic socket initialization'
'''
source=source.replace(anchor,replacement)
# Original runner reads only argv[1]; arguments2/3 belong to this wrapper.
exec(compile(source,str(ROOT/'scripts/run-net4e6c-matrix.py'),'exec'),{'__file__':str(ROOT/'scripts/run-net4e6c-matrix.py'),'__name__':'__main__','atomic_mapping':mapping,'atomic_target':target})
