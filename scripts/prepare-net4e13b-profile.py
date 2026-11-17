#!/usr/bin/env python3
"""HOST action3/ACK11 overlay; N=2 only; no native instruction edits."""
import argparse, importlib.util, json, shutil
from pathlib import Path
from modern_inputs import fingerprint, require_ignored_destination
ROOT = Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('host1_base', ROOT/'scripts/prepare-net4e8-profile.py')
base = importlib.util.module_from_spec(spec); spec.loader.exec_module(base)
PREFIX = '#include "net4e13b/observe.h"\n'
CALL = '    // 004c594c  e8bf10feff             -call 0x4a6a10\n    cpu.esp -= 4;\n    sub_4a6a10(app, cpu);\n    if (cpu.terminate) return;\n'
WRAPPED = '    { net4e13b::Scope net4e13b_scope(app,cpu,0x4c594c);\n'+CALL+'    }\n'
def adapt(text, part):
    if 'net4e13b::' in text: raise ValueError('Already adapted')
    if part == 27:
        assert text.count('net4e8::pendingAdmission(app,cpu,') == 2
        text = text.replace('net4e8::pendingAdmission(app,cpu,','net4e13b::pendingAdmission(app,cpu,')
    elif part == 30:
        assert text.count(CALL) == 1
        text = text.replace(CALL, WRAPPED)
        anchor = '    // 004c5951 '
        assert text.count(anchor) == 1
        text = text.replace(anchor,'    net4e13b::checkpoint(app,cpu,0x4c5951);\n'+anchor)
    else: raise ValueError('Only parts 27 and 30')
    return PREFIX + text.replace('net4e8::checkpoint(app,cpu,','net4e13b::checkpoint(app,cpu,')
def inputs():
    return {'net4e13bAdapter':fingerprint(Path(__file__)), **{'net4e13b'+n.title():fingerprint(ROOT/f'experiments/net4e13b/{n}.h') for n in ['admission','observe']}}
def verify(path):
    info = base.verify(path)
    for key, value in inputs().items():
        if info.get(key) != value: raise ValueError('Changed HOST11 overlay; regenerate separately')
    if info.get('net4e13bCallsites') != ['0x4c594c']: raise ValueError('Unexpected HOST11 callsite')
    return info
if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__); p.add_argument('--source',type=Path);p.add_argument('--output',type=Path);p.add_argument('--verify',type=Path);a=p.parse_args()
    if a.verify: verify(a.verify)
    else:
        info=base.verify(a.source);out=require_ignored_destination(a.output);shutil.copytree(a.source,out)
        for part in [27,30]:
            name=f'nfs3hp.{part}.cpp';(out/name).write_text(adapt((a.source/name).read_text(),part));info['files'][name]=fingerprint(out/name)
        info.update(inputs(),net4e13bCallsites=['0x4c594c'],net4e13bScope='HOST N2 action3 (20,11) only; other policies unchanged')
        (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n');verify(out);print(out)
