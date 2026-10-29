#!/usr/bin/env python3
"""Read pinned PE fog calls/options without running the game or a browser."""
import argparse
import json
from pathlib import Path
import struct
import sys
import re

ROOT=Path(__file__).resolve().parents[1]
sys.dont_write_bytecode=True
sys.path[:0]=[str(ROOT/'scripts'),str(ROOT/'disasm')]
from modern_inputs import verify_inputs,verify_generation,fingerprint
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32


def inspect(patch,generated,dll_directory):
    info=verify_generation(generated);paths=verify_inputs(patch,dll_directory)
    driver=pefile.PE(str(paths['voodoo2a.dll']));exe=pefile.PE(str(paths['nfs3.exe']))
    try:
        base=int(info['dllBases'][2],0)
        if base!=0xaa3200:raise ValueError('Unexpected relocated driver base')
        driver.relocate_image(base);decoder=Cs(CS_ARCH_X86,CS_MODE_32)
        expected={
            0xaa453d:'mov dword ptr [0xab468c], eax',
            0xaa4555:'mov dword ptr [0xab4690], eax',
            0xaa4566:'mov dword ptr [0xab4694], eax',
            0xaa5a80:'push 2',0xaa5a82:'call dword ptr [0xab4690]',
            0xaa5a89:'call dword ptr [0xab4694]',
            0xaa599c:'xor ebx, ebx',0xaa5b33:'push ebx',
            0xaa5c0c:'cmp dword ptr [ebp + 0x18], 0',0xaa5c10:'je 0xaa5b33',
            0xaa5c16:'push 2',0xaa5c29:'fdivrp st(1)',
            0xaa5c34:'call 0xaa4870',0xaa5c3d:'call dword ptr [0xab4694]',
            0xaa5c4e:'cmp eax, 0xf',0xaa5c60:'call dword ptr [0xab468c]',
            0xaa5f4a:'push 2',0xaa5f62:'push ebx',
            0xaa51d8:'push 0', # ARGB format in grSstWinOpen argument sequence.
            0xaa4836:'sar eax, 2',0xaa483f:'fadd qword ptr [0xab26bc]',
            0xaa4845:'fld qword ptr [0xab26c4]',0xaa4857:'and eax, 3',
            0xaa485a:'sub edx, eax',0xaa4862:'fdivp st(1)',
        }
        instructions={}
        for pc,want in expected.items():
            i=next(decoder.disasm(driver.get_data(pc-base,16),pc))
            actual=i.mnemonic+' '+i.op_str
            if actual!=want:raise ValueError(f'Fog instruction changed: {pc:x}: {actual}')
            instructions[hex(pc)]=actual
        calls={}
        for name,slot,want in [
            ('grFogColorValue',0xab468c,{0xaa5c60}),
            ('grFogMode',0xab4690,{0xaa5a82,0xaa5b34,0xaa5c18,0xaa5f51,0xaa5f63}),
            ('grFogTable',0xab4694,{0xaa5a89,0xaa5c3d})]:
            found=set();needle=b'\xff\x15'+struct.pack('<I',slot)
            for section in driver.sections:
                if not section.Characteristics&0x20:continue
                data=section.get_data();start=0
                while (offset:=data.find(needle,start))>=0:
                    found.add(base+section.VirtualAddress+offset);start=offset+len(needle)
            if found!=want:raise ValueError(f'Unexpected {name} call sites: {found}')
            calls[name]={'slot':hex(slot),'calls':[hex(n) for n in sorted(found)]}
        for pc,name in [(0xab2474,b'_grFogColorValue@4'),(0xab2488,b'_grFogMode@4'),(0xab2498,b'_grFogTable@4')]:
            if driver.get_data(pc-base,len(name)+1)!=name+b'\0':raise ValueError('Fog export name changed')
        for pc,fmt,want in [(0xab26bc,'<d',3.),(0xab26c4,'<d',2.),(0xab26cc,'<f',255.)]:
            if struct.unpack(fmt,driver.get_data(pc-base,struct.calcsize(fmt)))[0]!=want:raise ValueError('Fog node constant changed')
        for pc,want in {0x431c21:'and eax, dword ptr [0x6fd1d4]',
                        0x431c2d:'mov dword ptr [0x7a3a64], eax',
                        0x4b9fb9:'mov edx, dword ptr [0x6fbc1c]',
                        0x4bbb70:'cmp dword ptr [0x6fbc1c], 0',
                        0x47b38e:'cmp dword ptr [0x6fd1d8], 0',
                        0x41c68c:'cmp dword ptr [0x6fd1d8], 1',
                        0x422922:'cmp dword ptr [0x6fd1cc], 0',
                        0x45d957:'mov eax, dword ptr [0x6fd1cc]',
                        0x478352:'mov ebx, dword ptr [0x6fd4c8]',
                        0x47835f:'cmp dword ptr [0x6fd4cc], 0',
                        0x478393:'cmp dword ptr [0x6fd4cc], 0',
                        0x47836f:'push 0x53b238',0x47837d:'push 0x53b250',
                        0x4783a3:'push 0x53b268',0x4783b1:'push 0x53b280',
                        0x478418:'mov dword ptr [0x55d270], eax',
                        0x478460:'mov dword ptr [0x55d274], eax',
                        0x478e58:'mov ebx, dword ptr [0x55d270]',
                        0x470b2f:'mov edx, 0x64',0x470b34:'sub edx, eax',
                        0x470b55:'shl eax, 2',0x470b58:'add edx, eax',
                        0x470b5a:'imul edx, ecx',0x470b5d:'mov eax, 0xe',
                        0x47a8fe:'cmp dword ptr [0x6fbc2c], 2',
                        0x47a91f:'call 0x470b20'}.items():
            i=next(decoder.disasm(exe.get_data(pc-0x400000,16),pc))
            if i.mnemonic+' '+i.op_str!=want:raise ValueError('Modern graphics option consumer changed')
            instructions[hex(pc)]=want
        settings={};sharedBooleanLists=[]
        for address in range(0x5563e8,0x556d34,20):
            name,labels,callback,callback2,variable=struct.unpack('<5I',exe.get_data(address-0x400000,20))
            text=exe.get_string_at_rva(name-0x400000).decode('ascii')
            if text in ('cardetail','mirrorlevel','rearcamera','fog','viewangle','widescreen'):
                settings[text]={'entry':hex(address),'variable':hex(variable),'labels':hex(labels)}
            if labels==0x5561be:sharedBooleanLists.append(text)
        if len(settings)!=6:raise ValueError('Graphics binding list differs')
        if exe.get_data(0x5561be-0x400000,6)!=struct.pack('<3H',0xe5,0xe4,0):raise ValueError('Shared boolean labels changed')
        fogReferences={}
        for source in generated.glob('nfs3hp.*.cpp'):
            function=''
            for line in source.read_text().splitlines():
                if line.startswith('void Application::'):function=line.split('(')[0].split('::')[-1]
                if line.lstrip().startswith('// ') and '0x6fd1d4' in line:
                    pc=int(line.split()[1],16)
                    i=next(decoder.disasm(exe.get_data(pc-0x400000,16),pc))
                    entry=fogReferences.setdefault(hex(pc),{'instruction':i.mnemonic+' '+i.op_str,'functions':[]})
                    if function not in entry['functions']:entry['functions'].append(function)
        horizons={}
        for path in sorted((patch/'gamedata/tracks/trk000').glob('*.hrz')):
            text=re.sub(r'/\*.*?\*/','',path.read_text(encoding='latin1'),flags=re.S)
            values=[int(n) for n in re.findall(r'[-+]?\d+',text)]
            count=values[5]
            horizons[path.name]={'fingerprint':fingerprint(path),'baseRGB':values[:3],
                'baseDensityPercent':values[3],'pixmapPercent':values[4],
                'dynamicRegions':[{'start':values[6+i*15:10+i*15],
                    'apex':values[10+i*15:14+i*15],'end':values[14+i*15:18+i*15],
                    'slices':values[18+i*15:21+i*15]} for i in range(count)]}
        if len(horizons)!=4:raise ValueError('Hometown horizon variants missing')
        return {'inputs':info['inputs'],'instructions':instructions,'calls':calls,'settings':settings,
                'fogDirectReferences':fogReferences,'sharedBooleanLists':sharedBooleanLists,'hometownHorizons':horizons,
                'contract':'Pinned original Glide2 driver: mode 0/2, ARGB, copied 64-byte opacity table; API-level blend, not hardware bit-exact quantization.',
                'caveat':'Static decoding only; no driver/game startup, browser, scene or visual validation.'}
    finally:driver.close();exe.close()


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--patch-directory',type=Path,required=True)
    p.add_argument('--generated',type=Path,required=True)
    p.add_argument('--dll-directory',type=Path,default=ROOT/'nfs3hp')
    p.add_argument('--output',type=Path,required=True)
    a=p.parse_args();report=inspect(a.patch_directory,a.generated,a.dll_directory)
    output=a.output.resolve()
    if not any(output.is_relative_to(ROOT/n) for n in ('local','build')):raise ValueError('Evidence output must stay ignored')
    output.parent.mkdir(parents=True,exist_ok=True);output.write_text(json.dumps(report,indent=2)+'\n')
    print('FOG-PE-EVIDENCE-PASS:',len(report['instructions']),'pinned boundaries;',sum(len(v['calls']) for v in report['calls'].values()),'fog call sites;',len(report['settings']),'settings; no execution')
