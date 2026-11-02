"""Read-only instruction evidence; never execute or translate the Windows wrapper."""
from pathlib import Path
from capstone import Cs,CS_ARCH_X86,CS_MODE_32
from modern_inputs import fingerprint
from windows_graphics_reference import PINNED
import pefile

def inspect(root):
    path=Path(root)/'drivers/nglide/glide3x.dll'
    if fingerprint(path)['sha256']!=PINNED['drivers/nglide/glide3x.dll']:raise ValueError('Unverified historical nGlide binary')
    pins={0x100011fe:'jmp 0x10012860',0x10014043:'cmp eax, 0xc',
          0x10014048:'mov ax, word ptr [ebp]',0x1001404c:'mov dl, 0x11',
          0x1001404e:'shr eax, 0xc',0x10014051:'and al, 0xf',0x10014055:'imul dl',
          0x10014057:'mov byte ptr [esi + 3], al',0x1001405c:'mov al, byte ptr [ebp + 1]',
          0x1001405f:'and al, 0xf',0x10014061:'imul cl',0x10014063:'mov byte ptr [esi + 2], al',
          0x10014066:'mov al, byte ptr [ebp]',0x10014069:'shr al, 4',
          0x10014070:'mov byte ptr [esi + 1], al',0x10014076:'and al, 0xf',
          0x10014c38:'mov byte ptr [esi], al',0x10014c3a:'add esi, 4',0x10014c3d:'add ebp, 2'}
    pe=pefile.PE(str(path));decoder=Cs(CS_ARCH_X86,CS_MODE_32)
    try:
        for pc,expected in pins.items():
            i=next(decoder.disasm(pe.get_data(pc-0x10000000,16),pc))
            if i.mnemonic+' '+i.op_str!=expected:raise ValueError('ARGB4444 reference changed at '+hex(pc))
        return {'input':fingerprint(path),'pins':{hex(a):b for a,b in pins.items()},
                'conversion':'16-bit little-endian A4R4G4B4 -> BGRA8, each nibble*17; no alpha-conditioned RGB clearing in this branch',
                'limits':'Static historical1.05 conversion evidence only; not Windows GPU/filter/visual equivalence; 2.10 remains unmeasured'}
    finally:pe.close()
