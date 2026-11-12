#!/usr/bin/env python3
"""Add exact native role boundaries to a verified NET-2R/S overlay, separately."""
import argparse
import importlib.util
import json
from pathlib import Path
import shutil
from modern_inputs import fingerprint, require_ignored_destination

ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('net1_profile',ROOT/'scripts/prepare-net1-address-profile.py')
base=importlib.util.module_from_spec(spec);spec.loader.exec_module(base)
ANCHORS={25:{0x49e6e8:'8d049d00000000',0x49e800:'53'},26:{0x49ef95:'31c9'}}

def adapt(text,part):
    if 'nativeRoleCheckpoint(' in text:raise ValueError('Already adapted')
    for pc,code in ANCHORS[part].items():
        marker=f'    // {pc:08x}  {code} '
        if text.count(marker)!=1:raise ValueError(f'Changed native role anchor {pc:x}')
        text=text.replace(marker,f'    net1::nativeRoleCheckpoint(app,cpu,0x{pc:x});\n'+marker)
    assert text.startswith('#include "guest.h"\n')
    return text

def verify(path):
    info=base.verify(path)
    if info.get('automaticRoles')!=True or info.get('roleAdapter')!=fingerprint(Path(__file__)):
        raise ValueError('Missing or changed NET-3 role adapter')
    if info['roleAnchors']!=[hex(pc) for sites in ANCHORS.values() for pc in sites]:raise ValueError('Changed anchors')
    return info

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path)
    a=p.parse_args()
    if a.verify:verify(a.verify);return
    info=base.verify(a.source)
    assert info['summary33Admission'] and info['finish7Role']=='HOST/CLIENT'
    output=require_ignored_destination(a.output)
    texts={f'nfs3hp.{part}.cpp':adapt((a.source/f'nfs3hp.{part}.cpp').read_text(),part) for part in ANCHORS}
    shutil.copytree(a.source,output)
    info.update(automaticRoles=True,roleAdapter=fingerprint(Path(__file__)),roleAnchors=[hex(pc) for sites in ANCHORS.values() for pc in sites],roleSource=str(a.source.resolve()))
    for name,text in texts.items():
        (output/name).write_text(text);info['files'][name]=fingerprint(output/name)
    (output/'evidence.json').write_text(json.dumps(info,indent=2)+'\n')
    verify(output);print(output)
if __name__=='__main__':main()
