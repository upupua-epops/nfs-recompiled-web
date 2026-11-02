#!/usr/bin/env python3
"""Extract two verified translated driver fragments for an isolated CPU probe.

No game main, resource loading, draw call, or browser is executed. Binary-derived
fixture output must stay in a new ignored directory. No runtime code is patched.
"""
import argparse
from pathlib import Path
import re
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.dont_write_bytecode=True
sys.path[:0]=[str(ROOT/'scripts'),str(ROOT/'disasm')]
from modern_inputs import verify_inputs,verify_generation,require_ignored_destination
import pefile

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--patch-directory',type=Path,required=True)
    p.add_argument('--generated',type=Path,required=True)
    p.add_argument('--output',type=Path,required=True)
    a=p.parse_args();out=require_ignored_destination(a.output)
    info=verify_generation(a.generated);paths=verify_inputs(a.patch_directory,ROOT/'nfs3hp')
    base=int(info['dllBases'][2],0);image=pefile.PE(str(paths['voodoo2a.dll']))
    try:
        image.relocate_image(base)
        source=(a.generated/'voodoo2a.0.cpp').read_text()
        lines=['#include <lib/winapp.h>','namespace mipmap_fixture {',
               'inline void sub_aa7cb0(win32::WinApplication* app,x86::CPU& cpu) {app->dynamic_call(0xaa7cb0,cpu);}',
               '// Only the allocator dependency is modeled by the test; native bodies below are unchanged.']
        table=image.get_data(0xab3338-base,32)
        lines+=['inline const unsigned char tables[]={'+','.join(map(str,table))+'};']
        for start,end in [(0xaa54b0,0xaa5624),(0xaa5630,0xaa5682)]:
            begin=source.index(f'void sub_{start:x}(');finish=source.index('\n}',begin)+2
            fragment=source[begin:finish]
            rows=re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',fragment)
            cursor=start
            for address,hexbytes in rows:
                pc=int(address,16);raw=bytes.fromhex(hexbytes)
                # The translator may explicitly skip alignment padding. All
                # emitted instructions must match the accepted relocated image.
                if pc<cursor or pc+len(raw)>end or image.get_data(pc-base,len(raw))!=raw:
                    raise ValueError(f'Driver instruction mismatch: {pc:x}')
                cursor=pc+len(raw)
            if not rows or cursor!=end:raise ValueError('Incomplete native descriptor fragment')
            lines.append(fragment)
        lines+=['}'];out.parent.mkdir(parents=True,exist_ok=True)
        out.write_text('\n'.join(lines)+'\n')
        print('MIPMAP-FIXTURE-PASS: verified talloc/tupdate fragments and descriptor tables; no game execution')
    finally:image.close()

if __name__=='__main__':main()
