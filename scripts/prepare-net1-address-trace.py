#!/usr/bin/env python3
"""Add bounded read-only callback checkpoints to a NEW isolated NET-1 translation."""
import argparse
import json
from pathlib import Path
from modern_inputs import fingerprint, require_ignored_destination, verify_generation

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--game',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    a=p.parse_args();verify_generation(a.game);out=require_ignored_destination(a.output)
    source=a.game/'nfs3hp.11.cpp';text=source.read_text()
    start=text.index('void Application::sub_43f680(');end=text.index('\n}\n',start)+3
    body=text[start:end];pcs=[0x43f680,0x43f693,0x43f69f,0x43f6e2,0x43f6e7,0x43f6eb,0x43f6f0,0x43f6f3,0x43f6f8,0x43f709,0x43f711]
    for pc in pcs:
        marker=f'    // {pc:08x}  '
        if body.count(marker)!=1:raise ValueError(f'Changed instruction anchor: {pc:x}')
        body=body.replace(marker,f'    net1::addressCheckpoint(app,cpu,0x{pc:x});\n'+marker)
    text='#include "guest.h"\n'+text[:start]+body+text[end:]
    out.mkdir();generated=out/source.name;generated.write_text(text)
    (out/'evidence.json').write_text(json.dumps({'scope':'NET-1-only read-only observations; no guest instruction changed','source':str(source.resolve()),'before':fingerprint(source),'after':fingerprint(generated),'checkpoints':pcs,'adapter':fingerprint(Path(__file__))},indent=2)+'\n')
    print(generated)

if __name__=='__main__':main()
