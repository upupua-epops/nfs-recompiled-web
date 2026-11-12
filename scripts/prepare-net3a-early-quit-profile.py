#!/usr/bin/env python3
"""Add HOST-only original Quit32 scope to a verified NET-3 overlay, separately."""
import argparse,importlib.util,json,shutil
from pathlib import Path
from modern_inputs import fingerprint,require_ignored_destination
ROOT=Path(__file__).resolve().parents[1]
def module(name,file):
    spec=importlib.util.spec_from_file_location(name,ROOT/'scripts'/file)
    out=importlib.util.module_from_spec(spec);spec.loader.exec_module(out);return out
base=module('net3_profile','prepare-net3-role-profile.py')
fixture=module('net3a_fixture','prepare-net3a-early-quit-fixture.py')
POST={0x4c5911:'e8ea7ef6ff',0x4c591b:'89ec',0x4c5923:'c3'}
def adapt(text):
    text=fixture.early_scope(text)
    for pc,raw in POST.items():
        marker=f'    // {pc:08x}  {raw} '
        if text.count(marker)!=1:raise ValueError(f'Changed post-quit anchor {pc:x}')
        text=text.replace(marker,f'    net1::barriers::postEarlyQuit(app,cpu,0x{pc:x});\n'+marker)
    return text

def verify(path):
    info=base.verify(path)
    if info.get('earlyQuit32Admission')!=True or info.get('earlyQuitAdapter')!=fingerprint(Path(__file__)):
        raise ValueError('Missing or changed NET-3A adapter')
    if info.get('earlyQuitCallsite')!='0x4c590c' or info.get('earlyQuitArguments')!=[20,32] or info.get('earlyQuitRole')!='HOST':
        raise ValueError('Changed early Quit contract')
    return info

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path)
    a=p.parse_args()
    if a.verify:verify(a.verify);return
    info=base.verify(a.source);name='nfs3hp.30.cpp';text=adapt((a.source/name).read_text())
    out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
    (out/name).write_text(text);info['files'][name]=fingerprint(out/name)
    info.update(earlyQuit32Admission=True,earlyQuitAdapter=fingerprint(Path(__file__)),earlyQuitSource=str(a.source.resolve()),
        earlyQuitCallsite='0x4c590c',earlyQuitArguments=[20,32],earlyQuitRole='HOST',barrierOutcomeSchema=7)
    (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
if __name__=='__main__':main()
