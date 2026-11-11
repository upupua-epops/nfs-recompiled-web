#!/usr/bin/env python3
"""Original whole HOST exit helper and CLIENT33 caller fragment, not a UI replay."""
import argparse
import importlib.util
import json
from pathlib import Path
import re
from modern_inputs import fingerprint
ROOT=Path(__file__).resolve().parents[1]

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for key in ['game','binary','output']:p.add_argument('--'+key,type=Path,required=True)
    a=p.parse_args()
    spec=importlib.util.spec_from_file_location('summary_fixture',ROOT/'scripts/prepare-net2h-paired-fixture.py')
    m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
    m.FUNCTIONS|={0x44e4c0}
    m.HOOKS|={0x4a6a10,0x4a6c40,0x4a6b60,0x4a6b13,0x4a6af9,0x4a6ad8,0x4a6bd5,0x4a6bb2}
    m.CALLS=[('summaryExit',0x44e4ea,0x44e4f9,33,0)]
    m.CLIENT_CALLS={0x44e4ea:(0x4415c7,0x4415d6)}
    m.generate(a.game,a.binary,a.output)
    path=a.output/'net2h_fixture.h';text=path.read_text()
    text,n=re.subn(r'inline void call_host_0\(WinApplication\* app,x86::CPU& cpu\) {.*?\n}',
        'inline void call_host_0(WinApplication* app,x86::CPU& cpu) {\n    cpu.esp-=4; Methods::sub_44e4c0(app,cpu);\n}',text,flags=re.S);assert n==1
    anchor='    // 0044e4f4  e817850500             -call 0x4a6a10\n    cpu.esp -= 4;\n    sub_4a6a10(app, cpu);\n    if (cpu.terminate) return;'
    assert text.count(anchor)==1
    text=text.replace(anchor,'    { net1::BarrierCallScope summaryScope(app,cpu,0x44e4f4,net1::barriers::CallKind::Summary33);\n'+anchor+'\n    }')
    path.write_text(text)
    info=json.loads((a.output/'evidence.json').read_text())
    info.update(summary33Barrier=True,runtimeBarrierPhase=33,scope='NET-2S original HOST exit helper and CLIENT33 response; not a UI/results replay',generatedHeader=fingerprint(path),wrapper=fingerprint(Path(__file__)))
    (a.output/'evidence.json').write_text(json.dumps(info,indent=2)+'\n')
if __name__=='__main__':main()
