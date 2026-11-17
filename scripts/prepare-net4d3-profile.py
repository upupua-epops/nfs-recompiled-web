#!/usr/bin/env python3
"""Separate NET-4D3 overlay: only two audited readiness callers gain admission."""
import argparse
import importlib.util
import json
import shutil
from pathlib import Path
from modern_inputs import fingerprint, require_ignored_destination

ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('net3a_profile', ROOT/'scripts/prepare-net3a-early-quit-profile.py')
base = importlib.util.module_from_spec(spec)
spec.loader.exec_module(base)
HOOKS = [0x4a60e0,0x4a6c40,0x4a6c8b,0x4a6b60,0x4a6b67,0x4a6ccd,0x4a6c12,0x4a6c19,0x4a6c33,0x4a6c38]

def adapt(text, part):
    if 'net4d3::' in text:
        raise ValueError('Already adapted')
    if part == 25:
        for pc in [0x49acb1,0x49acc0]:
            old=f'net1::BarrierCallScope net2i_scope(app,cpu,0x{pc:x});'
            assert text.count(old)==1
            text=text.replace(old,f'net4d3::Scope net4d3_scope(app,cpu,0x{pc:x});')
    if part == 27:
        assert text.count('net1::barrierAdmission(app,cpu,')==2
        text=text.replace('net1::barrierAdmission(app,cpu,','net4d3::admit(app,cpu,')
        for pc in HOOKS:
            anchor=f'    // {pc:08x} '
            assert text.count(anchor)==1
            text=text.replace(anchor,f'    net4d3::checkpoint(app,cpu,0x{pc:x});\n'+anchor)
    return '#include "net4d3/admission.h"\n'+text

def verify(path):
    info=base.verify(path)
    if info.get('net4d3Adapter')!=fingerprint(Path(__file__)) or info.get('net4d3Policy')!=fingerprint(ROOT/'experiments/net4d3/admission.h'):
        raise ValueError('NET-4D3 profile/policy changed; regenerate separately')
    if info.get('net4d3Callsites')!=['0x49acb1','0x49acc0']:
        raise ValueError('Changed readiness callsites')
    return info

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--source',type=Path);parser.add_argument('--output',type=Path);parser.add_argument('--verify',type=Path)
    a=parser.parse_args()
    if a.verify:
        verify(a.verify)
    else:
        info=base.verify(a.source)
        output=require_ignored_destination(a.output)
        shutil.copytree(a.source,output)
        for part in [25,27]:
            name=f'nfs3hp.{part}.cpp'
            (output/name).write_text(adapt((a.source/name).read_text(),part))
            info['files'][name]=fingerprint(output/name)
        info.update(net4d3Adapter=fingerprint(Path(__file__)),net4d3Policy=fingerprint(ROOT/'experiments/net4d3/admission.h'),net4d3Callsites=['0x49acb1','0x49acc0'],net4d3Scope='Readiness HOST/second CLIENT only; later N barriers unchanged')
        (output/'evidence.json').write_text(json.dumps(info,indent=2)+'\n')
        verify(output)
        print(output)
