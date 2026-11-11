#!/usr/bin/env python3
"""NET-2M: same original NET-2L component with actual opt-in Continue scopes."""
import argparse
import importlib.util
import json
from pathlib import Path
from modern_inputs import fingerprint

ROOT=Path(__file__).resolve().parents[1]


def generate(game,binary,output):
    source=ROOT/'scripts/prepare-net2l-continue-fixture.py'
    spec=importlib.util.spec_from_file_location('net2l_fixture',source)
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    module.generate(game,binary,output,production=True)
    path=output/'evidence.json';data=json.loads(path.read_text())
    data.update(productionContinueWrapper=fingerprint(Path(__file__)),
                componentGenerator=fingerprint(source))
    path.write_text(json.dumps(data,indent=2)+'\n')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for key in ['game','binary','output']:parser.add_argument('--'+key,type=Path,required=True)
    args=parser.parse_args();generate(args.game,args.binary,args.output)
