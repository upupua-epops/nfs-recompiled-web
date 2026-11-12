#!/usr/bin/env python3
"""Original network action4 -> barrier32, then original teardown7; no UI replay."""
import argparse,importlib.util,json,re
from pathlib import Path
from modern_inputs import fingerprint
ROOT=Path(__file__).resolve().parents[1]

def early_scope(text):
    anchor=('    // 004c590c  e8ff10feff             -call 0x4a6a10\n'
            '    cpu.esp -= 4;\n    sub_4a6a10(app, cpu);\n    if (cpu.terminate) return;')
    if text.count(anchor)!=1 or 'NET-3A early-quit callsite' in text:raise ValueError('Changed or adapted early-quit CALL')
    return text.replace(anchor,'    { // NET-3A early-quit callsite\n'
        '    net1::BarrierCallScope net3a_scope(app,cpu,0x4c590c,net1::barriers::CallKind::EarlyQuit32);\n'+anchor+'\n    } // NET-3A early-quit callsite')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for k in ['game','binary','output']:p.add_argument('--'+k,type=Path,required=True)
    a=p.parse_args();spec=importlib.util.spec_from_file_location('early_fixture',ROOT/'scripts/prepare-net2h-paired-fixture.py')
    m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m)
    m.FUNCTIONS|={0x4c5720,0x4cc970,0x4eede0,0x42d800,0x436d40,0x42d940,0x4c5560,0x4eb360}
    m.HOOKS|={0x4a6a10,0x4a6c40,0x4a6b60,0x4a6b13,0x4a6af9,0x4a6ad8,0x4a6bd5,0x4a6bb2}
    m.CALLS=[('earlyQuit32',0x4c5902,0x4c5911,32,0),('finish7',0x4c5564,0x4c5573,7,0)];m.CLIENT_CALLS={}
    m.generate(a.game,a.binary,a.output)
    header=a.output/'net2h_fixture.h';text=header.read_text()
    for role in ['host','client']:
        for i,fn in [(0,'4c5720'),(1,'4c5560')]:
            argument=('cpu.eax='+('4' if role=='host' else '0')+'; ' if i==0 else '')
            text,n=re.subn(rf'inline void call_{role}_{i}\(WinApplication\* app,x86::CPU& cpu\) {{.*?\n}}',
                f'inline void call_{role}_{i}(WinApplication* app,x86::CPU& cpu) {{\n    '+argument+f'cpu.esp-=4; Methods::sub_{fn}(app,cpu);\n}}',text,flags=re.S);assert n==1
    for pc in [0x4c5573,0x4c559d]:
        marker=f'    // {pc:08x}  ';assert text.count(marker)==1
        text=text.replace(marker,f'    observe(app,cpu,0x{pc:x});\n'+marker)
    from net2i_profile import scope_sites
    text=scope_sites(text,[0x4c556e],finish_admission=True)
    text=early_scope(text);header.write_text(text)
    info=json.loads((a.output/'evidence.json').read_text())
    info.update(earlyQuitChain=True,runtimeBarrierPhase=32,finishAdmission=True,
        scope='NET-3A whole original 4c5720 action4/request32 and 4c5560 teardown7; declared frontend argument and empty key/reset queues; no UI/world replay',
        generatedHeader=fingerprint(header),wrapper=fingerprint(Path(__file__)))
    (a.output/'evidence.json').write_text(json.dumps(info,indent=2)+'\n')
if __name__=='__main__':main()
