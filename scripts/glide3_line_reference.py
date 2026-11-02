"""Read-only instruction pins: driver line ABI and historical wrapper depth.
No proprietary code is copied, translated or executed by this inspector.
"""
from pathlib import Path
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
import pefile
from modern_inputs import fingerprint
from windows_graphics_reference import PINNED

def inspect(root):
    root=Path(root);decoder=Cs(CS_ARCH_X86,CS_MODE_32);result={}
    binaries={
        'drivers/nglide/voodoo2a.dll':{0x60003f20:'push ebx',0x60003f3c:'add ebx, 0x8000000',0x60003f48:'add ecx, 0x4000000',0x60003f58:'fld dword ptr [edx + 0x18]',0x60003f5b:'fmul dword ptr [esp]',0x60003fc2:'call dword ptr [0x600114e8]',0x60003fcc:'ret 8'},
        'drivers/nglide/glide3x.dll':{0x10001145:'jmp 0x1001a540',0x1001ad3f:'cmp eax, 2',0x1001ad97:'fld dword ptr [0x100fd040]',0x1001ad9d:'fsub dword ptr [esp + 0x1c]',0x1001ada1:'fmul dword ptr [0x100fd05c]',0x1001adcb:'fmul dword ptr [0x100fd060]',0x1001ae09:'fcomp dword ptr [0x100fd038]',0x1001ae16:'mov dword ptr [esp + 0x2c], 0x3f7fff00'}}
    for relative,pins in binaries.items():
        path=root/relative
        if fingerprint(path)['sha256']!=PINNED[relative]:raise ValueError('Wrong local reference: '+relative)
        pe=pefile.PE(str(path))
        try:
            base=pe.OPTIONAL_HEADER.ImageBase
            for address,expected in pins.items():
                i=next(decoder.disasm(pe.get_data(address-base,16),address))
                if i.mnemonic+' '+i.op_str!=expected:raise ValueError('Line evidence changed at '+hex(address))
            result[relative]={'binary':fingerprint(path),'pins':{hex(a):s for a,s in pins.items()}}
        finally:pe.close()
    return result
