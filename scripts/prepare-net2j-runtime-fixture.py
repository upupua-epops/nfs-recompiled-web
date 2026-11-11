#!/usr/bin/env python3
"""NET-2J: original runtime barrier8 CALL + whole native EA stream functions.

Component fixture only. No SDL Escape, UI, world, tag8 coordination or fake ACK.
Production and NET-2I admission remain unchanged.
"""
import argparse
import importlib.util
import json
from pathlib import Path
from modern_inputs import fingerprint

ROOT=Path(__file__).resolve().parents[1]

def generate(game,binary,output):
    source=ROOT/'scripts/prepare-net2h-paired-fixture.py'
    spec=importlib.util.spec_from_file_location('net2h_fixture',source)
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    # The two roles use the SAME runtime CALL; unlike resource15+i, no loop index.
    # Original MOV EDX,8 / MOV EAX,30 and CALL are extracted, PE-byte checked.
    module.CALLS=[('runtimeCursor',0x4c56a9,0x4c56cc,8,0)]
    module.CLIENT_CALLS={}
    module.generate(game,binary,output)
    p=output/'evidence.json';data=json.loads(p.read_text())
    data.update(runtimeBarrierPhase=8,
        scope='NET-2J runtime barrier8 component; not an Escape/UI/race replay',
        wrapper=fingerprint(Path(__file__)),
        inheritedGenerator=fingerprint(source),
        coverage='original 4c56c7 CALL fragment and whole barrier/framing/callback functions; excludes tag8 target selection, Escape/UI/world')
    p.write_text(json.dumps(data,indent=2)+'\n')

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for key in ['game','binary','output']:p.add_argument('--'+key,type=Path,required=True)
    a=p.parse_args();generate(a.game,a.binary,a.output)
