"""Pinned, read-only evidence for the nGlide1.05 precision/state boundary.

No Windows code is executed, translated, copied into the backend or emulated.
Instruction/data assertions fail when the supplied reference changes.
"""
from pathlib import Path
import struct
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
from windows_graphics_reference import PINNED
from modern_inputs import fingerprint
import pefile

def inspect(root):
    root=Path(root);path=root/'drivers/nglide/glide3x.dll'
    if fingerprint(path)['sha256']!=PINNED['drivers/nglide/glide3x.dll']:raise ValueError('Wrong nGlide reference')
    pe=pefile.PE(str(path));decoder=Cs(CS_ARCH_X86,CS_MODE_32)
    pins={0x100010a5:'jmp 0x100116b0',0x100116e6:'cmp esi, 1',0x100116eb:'cmp esi, 2',
          0x100116f2:'push 0',0x100116f4:'push 0x1a',0x100116f7:'call dword ptr [ecx + 0xe4]',
          0x1001170e:'push 1',0x10011710:'push 0x1a',0x10011713:'call dword ptr [edx + 0xe4]',
          0x10011719:'mov dword ptr [0x13261ed0], esi',
          0x100052e4:'push 0x15',0x100052ef:'call dword ptr [ecx + 0x70]',
          0x10005308:'push 0x15',0x10005313:'call dword ptr [ecx + 0x70]',
          0x10005336:'push edx',0x10005346:'call dword ptr [ecx + 0x74]',
          0x100108b0:'push 0x101182d0',0x10010908:'setne al',0x1001090c:'push 7',
          0x1001090f:'call dword ptr [edx + 0xe4]',
          0x1001e5b4:'fmul dword ptr [0x100fd02c]',
          0x1001e800:'cmp eax, 2',0x1001e85b:'fcom dword ptr [0x100fd038]',
          0x1001e8ed:'fst dword ptr [0x13262188]',0x1001e91d:'mov dword ptr [0x13262188], 0x3f800000',
          0x1001e934:'fmul dword ptr [0x100fd0b4]',0x1001e94e:'fsub st(3)',0x1001e950:'fdiv st(2)',
          0x100183ca:'cmp eax, 2',0x100183e6:'jne 0x100183f5',
          0x10018418:'fsub st(2)',0x1001841a:'fmul dword ptr [0x100fd05c]',
          0x10018426:'fcomp dword ptr [0x100fd038]',0x10018433:'mov dword ptr [esp + 0x10], 0x3f7fff00',
          0x10026b15:'fld dword ptr [0x100fd040]',0x10026b1b:'fdiv dword ptr [esp + 8]',
          0x10026bd2:'call dword ptr [edx + 0x54]'}
    try:
        for address,expected in pins.items():
            i=next(decoder.disasm(pe.get_data(address-0x10000000,16),address))
            if i.mnemonic+' '+i.op_str!=expected:raise ValueError('Reference changed at '+hex(address))
        constants={hex(rva):struct.unpack('<f',pe.get_data(rva,4))[0] for rva in [0xfd02c,0xfd030,0xfd038,0xfd040,0xfd05c,0xfd060,0xfd064,0xfd0b4,0xfd020]}
        assert constants['0xfd02c']==2**-16 and constants['0xfd038']==65536 and constants['0xfd040']==1
        assert pe.get_data(0xfd05c,4)==bytes.fromhex('e4380e3f')
        return {'binary':fingerprint(path),'pins':{hex(a):s for a,s in pins.items()},'constants':constants,
                'dither':'Glide0 -> D3DRS_DITHERENABLE FALSE; Glide1/2 -> TRUE; requested enum cached',
                'colorTargets':'two CreateRenderTarget(format21=A8R8G8B8) calls; not 565 target quantization',
                'precision':'CPU x87 vertex calculations stored as floats; D3D GPU arithmetic/dither realization not measured',
                'depth':'Z input scaled by2^-16; W has separate Q mapping, not D3DZB_USEW nor a Z alias',
                'limits':'Static Windows evidence; does not certify a Windows GPU dither pattern or screenshots'}
    finally:pe.close()
