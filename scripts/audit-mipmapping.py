#!/usr/bin/env python3
"""Verify narrow texture-descriptor evidence without executing game code."""
import argparse
from collections import Counter
import importlib.util
import json
from pathlib import Path
import re
import struct
import sys
ROOT=Path(__file__).resolve().parents[1]
sys.dont_write_bytecode=True
sys.path[:0]=[str(ROOT/'scripts'),str(ROOT/'disasm')]
from modern_inputs import verify_generation,verify_inputs,fingerprint,require_ignored_destination
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32

def inspect(patch,generated,log):
    info=verify_generation(generated);inputs=verify_inputs(patch,ROOT/'nfs3hp')
    spec=importlib.util.spec_from_file_location('native_audit',ROOT/'scripts/audit-object-texture-flow.py')
    helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
    image=pefile.PE(str(inputs['nfs3.exe']));driver=pefile.PE(str(inputs['voodoo2a.dll']))
    try:
        base=int(info['dllBases'][2],0);driver.relocate_image(base);cs=Cs(CS_ARCH_X86,CS_MODE_32)
        rows,checked=helper.instructions(generated,'nfs3hp',image,0x400000,cs)
        # Existing loader pairs this exact symbol with the destination slot.
        symbol,target=struct.unpack('<2I',image.get_data(0x4f8470-0x400000,8))
        assert image.get_string_at_rva(symbol-0x400000)==b'_THRASH_talloc@20' and target==0x9ef968
        ordered=sorted(rows);calls=[]
        for index,pc in enumerate(ordered):
            if rows[pc]['text']!='call dword ptr [0x9ef968]':continue
            setup=ordered[max(0,index-20):index]
            pushes=[p for p in setup if rows[p]['text'].startswith('push ')][-5:]
            assert len(pushes)==5
            first=checked(pushes[0]);proven=first['instruction']=='push 0'
            if pc==0x4d6601:
                assert rows[0x4d65f2]['text']=='test ecx, ecx' and rows[0x4d65f4]['text']=='jne 0x4d663a'
                assert first['instruction']=='push ecx'
                proven=True # Fallthrough after ECX==0; branch path bypasses this call.
            calls.append({'call':checked(pc),'pushes':[checked(p) for p in pushes],
                          'fifthArgumentZero':proven})
        assert len(calls)==13 and all(c['fifthArgumentZero'] for c in calls)
        api=helper.inspect(patch,generated,ROOT/'nfs3hp')['driverAPIs']
        logtext=log.read_text(errors='replace') if log else ''
        requests=Counter()
        for line in logtext.splitlines():
            if '[glide requested]' in line and any('state='+s+' ' in line for s in ['mipmap','lodBiasFloatBits','uploadEvenOdd','sourceEvenOdd','filter','clamp']):
                values=dict(re.findall(r'(\w+)=([^\s]+)',line));requests[(values['state'],values['a'],values['b'])]+=1
        return {'inputs':info['inputs'],'driverBase':hex(base),'nativeTallocCalls':calls,
            'driverAPIs':{k:api[k] for k in ['grTexMipMapMode@12','grTexLodBiasValue@8','grTexDownloadMipMap@16','grTexSource@16','grTexFilterMode@12','grTexClampMode@12']},
            'historicalLog':{'path':str(log),'fingerprint':fingerprint(log),'requests':[{'state':k[0],'a':k[1],'b':k[2],'count':v} for k,v in requests.items()],
                'boundedUploads':dict(Counter('format='+fmt+' lod='+lod for fmt,lod in re.findall(r'format=(\d+) lod=(\d+\.\.\d+)',logtext)))} if log else None,
            'limits':'Static call arguments and bounded historical logs only. No full runtime chain inventory, GPU validation or claim about unrelated geometry/texture symptoms.'}
    finally:image.close();driver.close()

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--patch-directory',type=Path,required=True);p.add_argument('--generated',type=Path,required=True)
    p.add_argument('--log',type=Path);p.add_argument('--output',type=Path,required=True);a=p.parse_args();out=require_ignored_destination(a.output)
    result=inspect(a.patch_directory,a.generated,a.log);out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(result,indent=2)+'\n')
    print('MIPMAP-STATIC-PASS: 13 verified native talloc sites request zero smaller levels; driver calls and bounded historical requests recorded; no game execution')
