#!/usr/bin/env python3
"""Pinned runtime8 original CALL with explicit production NET-2K scope."""
import argparse,importlib.util,json
from pathlib import Path
from modern_inputs import fingerprint
ROOT=Path(__file__).resolve().parents[1]

def generate(game,binary,output):
    source=ROOT/'scripts/prepare-net2h-paired-fixture.py'
    spec=importlib.util.spec_from_file_location('net2h_fixture',source)
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    module.CALLS=[('runtimeCursor',0x4c56a9,0x4c56cc,8,2591)]
    module.CLIENT_CALLS={}
    module.generate(game,binary,output,common_admission=True,runtime8=True)
    p=output/'evidence.json';data=json.loads(p.read_text())
    data.update(runtimeBarrierPhase=8,
        scope='NET-2K runtime barrier8 component; not an Escape/UI/race replay',
        wrapper=fingerprint(Path(__file__)),runtimeTarget=2591,
        indexMeaning='runtime8 caller ECX is the established input target, not a machine index')
    p.write_text(json.dumps(data,indent=2)+'\n')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for key in ['game','binary','output']:p.add_argument('--'+key,type=Path,required=True)
    a=p.parse_args();generate(a.game,a.binary,a.output)
