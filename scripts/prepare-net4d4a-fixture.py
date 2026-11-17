#!/usr/bin/env python3
"""Audit-only Loading fixture: whole function and explicitly bounded source-loop component.

No admission implementation/guard is changed. The component omits the UI and
redistribution passes; it is never registered as a replacement native function.
"""
import argparse
import importlib.util
import json
import re
from pathlib import Path
from modern_inputs import fingerprint
from net2i_profile import scope_sites
ROOT = Path(__file__).resolve().parents[1]

def load(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module

def main():
    p = argparse.ArgumentParser(description=__doc__)
    for name in ['game', 'binary', 'output']:
        p.add_argument('--'+name, type=Path, required=True)
    a = p.parse_args()
    # Existing bootstrap, real assets, whole dependency closure, original bytes.
    base = load('frontend', ROOT/'scripts/prepare-net4d1b-fixture.py')
    base.SEEDS.add(0x49bab0)
    base.main()
    header = a.output/'net2h_fixture.h'
    text = header.read_text()
    # Exactly the existing NET-4D3 readiness hooks/policy; no resource admission.
    assert text.count('net1::BarrierCallScope net2i_scope') == 2
    text = text.replace('net1::BarrierCallScope net2i_scope', 'net4d3::Scope net2i_scope')
    assert text.count('net1::barrierAdmission(app,cpu,') == 2
    text = text.replace('net1::barrierAdmission(app,cpu,', 'net4d3::admit(app,cpu,')
    for pc in [0x4a60e0, 0x4a6c8b, 0x4a6b60, 0x4a6b67,
               0x4a6c40, 0x4a6ccd, 0x4a6c12, 0x4a6c19, 0x4a6c33, 0x4a6c38]:
        anchor = f'    // {pc:08x} '
        assert text.count(anchor) == 1
        text = text.replace(anchor, f'    net4d3::checkpoint(app,cpu,0x{pc:x});\n'+anchor)
    begin = text.index('inline void Methods::sub_49bab0(')
    end = text.index('\n}\n', begin)+3
    original = text[begin:end]
    # Observe actual original calls using the UNCHANGED two-machine resource
    # scopes. For N>2 these remain rejected, as in the supplied Safari preview.
    body = original.replace('Methods::sub_4a6a10(app, cpu)', 'sub_4a6a10(app, cpu)')
    body = scope_sites(body, [0x49bb07, 0x49bb83, 0x49bc3b, 0x49bc5c])
    body = body.replace('    sub_4a6a10(app, cpu)', '    Methods::sub_4a6a10(app, cpu)')
    text = text[:begin]+body+text[end:]
    # Component executes authentic prologue, role/resource-owner loop including
    # actual car predicates/metadata/chunks, and authentic stack epilogue.
    # It does not claim to execute omitted Loading UI or redistribution code.
    prologue = body[body.index('    // 0049bab0 '):body.index('    // 0049bac4 ')]
    loop = body[body.index('L_0x0049bae3:'):body.index('L_0x0049bb8b:')].replace('L_0x0049bae3:\n','',1)
    epilogue = body[body.index('L_0x0049bc64:'):body.rindex('\n}')]
    fragment = prologue+loop+'L_0x0049bb8b:\n'+epilogue.replace('L_0x0049bc64:\n','')
    fragment = re.sub(r'(?<!::)sub_([0-9a-f]+)\(app, cpu\)', r'Methods::sub_\1(app, cpu)', fragment)
    # PE verification independent of generation, including omitted-path boundaries.
    import sys
    sys.path.insert(0, str(ROOT/'disasm'))
    import pefile
    pe = pefile.PE(str(a.binary))
    checked = []
    for pc, raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]', body):
        encoded = bytes.fromhex(raw)
        assert pe.get_data(int(pc,16)-0x400000,len(encoded)) == encoded
        checked.append({'pc':'0x'+pc, 'bytes':raw})
    text += '\nnamespace net2h {\ninline void sourceLoopFragment(WinApplication* app,x86::CPU& cpu){\n'+fragment+'\n}\n}\n'
    header.write_text(text)
    # Reproducible test-control adapter, no edits to shared tests/generated game.
    control = (ROOT/'tests/net4d1_start.cpp').read_text()
    anchor = '  default:assert(false);'
    assert control.count(anchor) == 1
    control = control.replace(anchor, '''  // Whole native Loading attempt: unsupported UI remains an explicit failure.
  case 10:result=invoke(0x49bab0);break;
  // Separately named component, never registered as sub_49bab0.
  case 11:{const auto before=cpu;cpu.esp-=4;
   net2h::sourceLoopFragment(app,cpu);assert(cpu.esp==before.esp);
   result=cpu.eax;cpu=before;break;}
'''+anchor)
    (a.output/'net4d4a_control.h').write_text(control)
    manifest = a.output/'evidence.json'
    info = json.loads(manifest.read_text())
    info.update(generatedHeader=fingerprint(header), control=fingerprint(a.output/'net4d4a_control.h'),
                wrapper=fingerprint(Path(__file__)), controlSource=fingerprint(ROOT/'tests/net4d1_start.cpp'),
                policy=fingerprint(ROOT/'experiments/net4d3/admission.h'),
                wholeLoadingInstructions=checked,
                componentRanges=['49bab0..49bac4 exclusive (original frame)',
                                 '49bae3..49bb8b exclusive (original role/source loop)',
                                 '49bc64..49bc70 inclusive (original epilogue)'],
                omitted='Loading UI 444be0 and 15 original UI pumps; redistribution 23+i and successors',
                scope='Audit-only whole Loading attempt plus explicitly partial native source-loop reproduction; no new admission')
    manifest.write_text(json.dumps(info,indent=2)+'\n')
if __name__ == '__main__':
    main()
