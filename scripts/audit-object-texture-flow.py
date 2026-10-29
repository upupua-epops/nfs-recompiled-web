#!/usr/bin/env python3
"""Verify native object/texture evidence without executing any game code.

Requires the already approved local Capstone environment. Reports stay ignored;
reference executables/resources are opened read-only. Static paths are not proof
that a particular visible tree, texture, or API state ran in the user's session.
"""
import argparse
import json
from pathlib import Path
import re
import struct
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.dont_write_bytecode=True
sys.path[:0]=[str(ROOT/'scripts'),str(ROOT/'disasm')]
from modern_inputs import verify_generation,verify_inputs,fingerprint
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32


def instructions(generated,prefix,pe,base,decoder):
    rows={}
    for file in sorted(generated.glob(prefix+'.[0-9]*.cpp')):
        function=''
        for line in file.read_text().splitlines():
            match=re.match(r'void (?:Application::)?(sub_[0-9a-f]+)\(',line)
            if match:function=match[1]
            match=re.match(r'\s*// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+](.*)',line)
            if not match:continue
            pc=int(match[1],16);raw=bytes.fromhex(match[2])
            # Verify on demand to avoid treating other uncertain CRT/data paths
            # as executed or expanding this audit into their deferred analysis.
            rows.setdefault(pc,{'function':function,'raw':raw,'text':match[3].strip()})
    def checked(pc):
        row=rows[pc];actual=pe.get_data(pc-base,len(row['raw']))
        decoded=next(decoder.disasm(actual,pc),None)
        if actual!=row['raw'] or not decoded or decoded.size!=len(actual):
            raise ValueError(f'Instruction/PE mismatch at {pc:x}')
        text=(decoded.mnemonic+' '+decoded.op_str).strip()
        if text!=row['text']:raise ValueError(f'Decoding mismatch at {pc:x}: {text}')
        return {'address':hex(pc),'function':row['function'],'instruction':text}
    return rows,checked


def inspect(patch,generated,dlls):
    info=verify_generation(generated);paths=verify_inputs(patch,dlls)
    exe=pefile.PE(str(paths['nfs3.exe']));driver=pefile.PE(str(paths['voodoo2a.dll']))
    try:
        base=int(info['dllBases'][2],0);driver.relocate_image(base)
        decoder=Cs(CS_ARCH_X86,CS_MODE_32)
        native,check=instructions(generated,'nfs3hp',exe,0x400000,decoder)
        bridge,check_driver=instructions(generated,'voodoo2a',driver,base,decoder)
        bindings={}
        for pc in range(0x5563e8,0x556d34,20):
            name,labels,_,_,variable=struct.unpack('<5I',exe.get_data(pc-0x400000,20))
            name=exe.get_string_at_rva(name-0x400000).decode('ascii')
            if name in ['viewlevel','hrzlevel','sfxlevel','cardetail','mirrorlevel']:
                bindings[name]={'binding':hex(pc),'variable':hex(variable),'labels':hex(labels)}
        if bindings['viewlevel']['variable']!='0x6fbc28':raise ValueError('View distance binding changed')
        language=(patch/'fedata/text/text.eng').read_bytes()
        for setting in bindings.values():
            setting['englishLabels']=[]
            for token in struct.unpack('<8H',exe.get_data(int(setting['labels'],0)-0x400000,16)):
                if not token:break
                offset=struct.unpack_from('<I',language,token*4)[0]
                setting['englishLabels'].append(language[offset:language.index(b'\0',offset)].decode('ascii'))
        if bindings['viewlevel']['englishLabels']!=['Full','Far','Medium','Close']:
            raise ValueError('View Distance labels differ from the audited resource')
        pcs=[0x419c2b,0x419c35,0x419c3a,0x419c82,0x419c8e,0x419ce9,
             0x41d626,0x41d62b,0x41d639,0x41d645,0x41d657,0x41d6a0,
             0x41ce03,0x41ce34,0x41ce41,0x41ce44,0x41ce47,0x41ce4c,
             0x41ce53,0x41ce55,0x41ce5c,0x41ce64,0x41ce6a,0x41ce7e,
             0x41ce85,0x41ce98,0x41ce9b,0x41aa64,0x41aa6a,0x41aa6f,
             0x41aa75,0x41aa77,0x41aa7b,0x41aa80,0x41aa86,0x41aa8a,0x41aa90,
             0x47a8fe,0x47b380,0x4cbdcc,0x4cbdd1,0x4cbdd7,0x4cbdde,0x4cbde4,0x4cbde9]
        object_evidence=[check(pc) for pc in pcs]
        # Record real option tables locally; do not publish original resource data.
        ranges=[list(struct.unpack('<32H',exe.get_data(0x41d6e4-0x400000+i*64,64))) for i in range(4)]
        thresholds=struct.unpack('<4f',exe.get_data(0x4ca480-0x400000,16))
        apis={};ordered=sorted(bridge);image=driver.get_memory_mapped_image()
        for name in ['grTexFilterMode@12','grTexClampMode@12','grTexMipMapMode@12',
                     'grTexLodBiasValue@8','grTexDownloadMipMap@16','grTexSource@16',
                     'grClipWindow@16','grCullMode@4','grAlphaTestReferenceValue@4',
                     'grAlphaTestFunction@4','grChromakeyMode@4']:
            symbol=b'_'+name.encode()+b'\0';rva=image.find(symbol)
            if rva<0:raise ValueError('Missing driver symbol '+name)
            refs=[pc for pc,row in bridge.items() if row['text']=='push '+hex(base+rva)]
            slots=[]
            for pc in refs:
                index=ordered.index(pc)
                resolved=False
                # The loader sometimes pushes the next lookup's arguments
                # before storing the previous GetProcAddress result.
                for candidate in ordered[index+1:index+17]:
                    row=bridge[candidate]
                    if row['text']=='call dword ptr cs:[0xab13d8]':
                        if resolved:raise ValueError('Missing GetProcAddress result store '+name)
                        check_driver(candidate);resolved=True;continue
                    if not resolved:continue
                    match=re.fullmatch(r'mov dword ptr \[(0x[0-9a-f]+)\], eax',row['text'])
                    if match:
                        check_driver(pc);check_driver(candidate);slots.append(int(match[1],16));break
            if len(slots)!=1:raise ValueError('Ambiguous import slot '+name)
            calls=[]
            for index,pc in enumerate(ordered):
                if bridge[pc]['text']=='call dword ptr ['+hex(slots[0])+']':
                    # Argument setup is evidence, not speculative runtime values.
                    calls.append({'call':check_driver(pc),'setup':[check_driver(q) for q in ordered[max(0,index-5):index]]})
            apis[name]={'slot':hex(slots[0]),'calls':calls}
        # Independently recognized argument sequences: info/evenOdd/address/TMU
        # in THRASH_settexture and THRASH_tupdate. Catch off-by-one import pairing.
        if apis['grTexSource@16']['slot']!='0xab46d4' or apis['grTexDownloadMipMap@16']['slot']!='0xab46c8':
            raise ValueError('Texture import/result association changed')
        frd=patch/'gamedata/tracks/trk000/tr00.frd'
        header=frd.read_bytes()[:32]
        profiles=[{'label':bindings['viewlevel']['englishLabels'][i],'index':i,
            'mainDayRange30':row[0],'mainDayBlockCutoff34':row[1],
            'mainDayLod40':row[2],'mainDayLod44':row[3]} for i,row in enumerate(ranges)]
        return {'inputs':info['inputs'],'bindings':bindings,'objectInstructions':object_evidence,
                'mainDayVisibilityProfiles':profiles,
                'nativeViewRangeTableWords':ranges,'viewThresholdMultipliers':thresholds,
                'hometownFRD':{'fingerprint':fingerprint(frd),'headerLastBlockIndex':struct.unpack_from('<I',header,28)[0]},
                'driverAPIs':apis,
                'limits':'Static verified instructions only; exact visible-object identity, GPU residency, runtime state use and symptom attribution need manual evidence.'}
    finally:exe.close();driver.close()


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--patch-directory',type=Path,required=True)
    parser.add_argument('--generated',type=Path,required=True)
    parser.add_argument('--dll-directory',type=Path,default=ROOT/'nfs3hp')
    parser.add_argument('--output',type=Path,required=True)
    args=parser.parse_args();out=args.output.resolve()
    if not any(out.is_relative_to(ROOT/p) for p in ['local','build']):raise ValueError('Keep evidence ignored')
    result=inspect(args.patch_directory,args.generated,args.dll_directory)
    out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(result,indent=2)+'\n')
    print('OBJECT-TEXTURE-STATIC-PASS:',len(result['objectInstructions']),'native sites,',len(result['driverAPIs']),'driver APIs; no execution')
