#!/usr/bin/env python3
"""Read-only inspection of the supplied Windows Modern Patch graphics route.

No DLL loading/execution, translation or external implementation reuse. Reports
contain metadata and checked instruction observations, never resource payloads.
"""
import argparse
import configparser
import json
from pathlib import Path
import struct
import sys

ROOT=Path(__file__).resolve().parents[1]
sys.dont_write_bytecode=True
sys.path[:0]=[str(ROOT/'scripts'),str(ROOT/'disasm')]
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
from modern_inputs import fingerprint,require_ignored_destination

PINNED={
    'nfs3.exe':'240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6',
    'drivers/nglide/voodoo2a.dll':'f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b',
    'drivers/nglide/glide3x.dll':'87842a85d1bfda4217e691a9d4412915c74905eed818c5a727e2f2d6b814edb6',
}

def version_info(pe):
    result={}
    for group in getattr(pe,'FileInfo',[]) or []:
        for item in group if isinstance(group,list) else [group]:
            for table in getattr(item,'StringTable',[]) or []:
                for k,v in table.entries.items():
                    result[k.decode(errors='replace') if isinstance(k,bytes) else str(k)]=v.decode(errors='replace') if isinstance(v,bytes) else str(v)
    return result

def inspect(root):
    root=Path(root);files={p.relative_to(root).as_posix():fingerprint(p) for p in sorted(root.rglob('*')) if p.is_file()}
    for name,digest in PINNED.items():
        if files[name]['sha256']!=digest:raise ValueError('Unsupported Windows reference: '+name)
    configuration={}
    for path in [root/'nfs3.ini',*sorted((root/'drivers').glob('*/thrash.ini'))]:
        parser=configparser.RawConfigParser();parser.optionxform=str
        parser.read_string(path.read_text(encoding='ascii'))
        configuration[path.relative_to(root).as_posix()]={s:dict(parser[s]) for s in parser.sections()}
    binaries=[]
    for path in [root/'nfs3.exe',*sorted((root/'drivers').glob('*/*.dll'))]:
        pe=pefile.PE(str(path))
        try:
            binaries.append({'path':path.relative_to(root).as_posix(),**fingerprint(path),'versions':version_info(pe),
                'imports':{entry.dll.decode(errors='replace'):[symbol.name.decode(errors='replace') if symbol.name else '#'+str(symbol.ordinal) for symbol in entry.imports] for entry in getattr(pe,'DIRECTORY_ENTRY_IMPORT',[])},
                'exports':{s.name.decode(errors='replace'):hex(pe.OPTIONAL_HEADER.ImageBase+s.address) for s in getattr(getattr(pe,'DIRECTORY_ENTRY_EXPORT',None),'symbols',[]) if s.name}})
        finally:pe.close()
    driver=pefile.PE(str(root/'drivers/nglide/voodoo2a.dll'));wrapper=pefile.PE(str(root/'drivers/nglide/glide3x.dll'))
    decoder=Cs(CS_ARCH_X86,CS_MODE_32)
    def checked(pe,pc,expected):
        i=next(decoder.disasm(pe.get_data(pc-pe.OPTIONAL_HEADER.ImageBase,16),pc))
        text=(i.mnemonic+' '+i.op_str).strip()
        if text!=expected:raise ValueError(f'Windows reference instruction differs at {pc:x}: {text}')
        return {'pc':hex(pc),'instruction':text}
    try:
        slots={}
        for pc in (0x60001150,0x600011a0,*range(0x60001238,0x60001290,8),0x600012b8):
            name,slot=struct.unpack('<2I',driver.get_data(pc-0x60000000,8))
            slots[driver.get_string_at_rva(name-0x60000000).decode()]=hex(slot)
        if slots['_grTexClampMode@12']!='0x600110b8' or slots['_grTexDownloadMipMapLevelPartial@40']!='0x600110dc':
            raise ValueError('Unexpected graphics loader table')
        pins=[(0x6000251f,'mov edx, dword ptr [esp + 0x30]'),(0x6000252a,'sub eax, edx'),
              (0x60002678,'mov ebp, dword ptr [ecx + 0x10]'),(0x600026ab,'call dword ptr [0x600110dc]'),
              (0x600026c7,'dec esi'),(0x600026cc,'add ebp, eax'),(0x6000270a,'call 0x60002660'),
              (0x600027aa,'call dword ptr [0x600110b4]'),(0x60002d5b,'call dword ptr [0x600110b8]'),
              (0x60003128,'xor eax, eax'),(0x6000312f,'xor eax, eax'),
              (0x60002fff,'call dword ptr [0x6001109c]'),(0x60003258,'call dword ptr [0x600110bc]'),
              (0x60001a12,'push 0xa'),(0x60001a14,'call dword ptr [0x600110c0]'),
              (0x60001a1b,'mov dword ptr [0x6000fd24], eax'),(0x60001a20,'mov dword ptr [0x6000fd30], eax')]
        observations=[checked(driver,pc,text) for pc,text in pins]
        wrapper_pins=[(0x10001023,'jmp 0x10012170'),(0x100121e7,'test edi, edi'),(0x100121eb,'push 1'),
            (0x100121ef,'push 3'),(0x100121f3,'push 1'),(0x100121fc,'call dword ptr [ecx + 0x114]'),
            (0x10012235,'test ebx, ebx'),(0x10012239,'push 1'),(0x1001223d,'push 3'),
            (0x10012241,'push 2'),(0x1001224a,'call dword ptr [ecx + 0x114]'),
            (0x10011f74,'push 2'),(0x10011f76,'push 7'),(0x10011f8e,'mov dword ptr [esp + 0x10], 0xbf800000'),
            (0x10011f9d,'push 8'),(0x100123b2,'ret 8')]
        wrapper_obs=[checked(wrapper,pc,text) for pc,text in wrapper_pins]
        lod=list(driver.get_data(0xfe34,12));dimensions=list(struct.unpack('<12I',driver.get_data(0xfe70,48)))
        if lod!=list(range(12)) or dimensions!=[1<<i for i in range(12)]:raise ValueError('Modern texture dimension tables changed')
        return {'route':'nfs3.ini ThrashDriver=nglide -> Modern Glide3x THRASH 1.3.0 -> nGlide 1.05 -> D3D9',
            'referenceRoot':str(root),'files':files,'binaries':binaries,'configuration':configuration,'driverSlots':slots,
            'driverObservations':observations,'wrapperObservations':wrapper_obs,
            'textureDimensions':dimensions,'glide3LodLog2':lod,
            'limits':'Static reference inspection only. Conditional wrapper mip-filter state is not proof of generated/uploaded full chains or actual Windows pixels. No executable/DLL was run.'}
    finally:driver.close();wrapper.close()

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--patch-root',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    args=p.parse_args();out=require_ignored_destination(args.output);info=inspect(args.patch_root)
    out.parent.mkdir(parents=True,exist_ok=True);out.write_text(json.dumps(info,indent=2)+'\n')
    print('WINDOWS-GRAPHICS-STATIC-PASS:',len(info['binaries']),'PE metadata records,',len(info['driverObservations'])+len(info['wrapperObservations']),'pinned instructions, 1..2048 dimension tables; no Windows/game execution')
