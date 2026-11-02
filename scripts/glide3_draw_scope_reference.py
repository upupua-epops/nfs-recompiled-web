"""Read-only CFG proof for bounded native THRASH drawing scopes."""
from pathlib import Path
import pefile
from capstone import Cs,CS_ARCH_X86,CS_MODE_32,CS_OP_IMM,CS_OP_MEM
from modern_inputs import fingerprint

SHA='f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b'
SCOPES=[('drawquad',0x3480,16),('drawquadmesh',0x35f0,12),('drawtri',0x37a0,12),
        ('drawtrimesh',0x38a0,12),('drawtristrip',0x39d0,8),('drawtrifan',0x3d90,8),
        ('drawline',0x3f20,8),('drawlinemesh',0x3fd0,12),('drawlinestrip',0x40b0,8)]

def inspect(path):
    path=Path(path)
    if fingerprint(path)['sha256']!=SHA:raise ValueError('Wrong THRASH binary')
    pe=pefile.PE(str(path));d=Cs(CS_ARCH_X86,CS_MODE_32);d.detail=True
    exports={e.name.decode():e.address for e in pe.DIRECTORY_ENTRY_EXPORT.symbols if e.name}
    results=[]
    try:
        for name,start,pop in SCOPES:
            assert exports[f'_THRASH_{name}@{pop}']==start
            end=min(rva for rva in exports.values() if rva>start)
            work=[0x60000000+start];seen=set();calls=set();returns=set()
            while work:
                pc=work.pop()
                if pc in seen:continue
                if not 0x60000000+start<=pc<0x60000000+end:raise ValueError('Scope leaves native function')
                i=next(d.disasm(pe.get_data(pc-0x60000000,16),pc),None)
                if not i:raise ValueError('Cannot decode reachable instruction')
                seen.add(pc);following=pc+i.size
                if i.mnemonic=='ret':
                    assert i.operands and i.operands[0].imm==pop
                    returns.add(pc);continue
                if i.mnemonic=='call':
                    op=i.operands[0]
                    if op.type!=CS_OP_MEM or op.mem.base or op.mem.index or op.mem.disp not in [0x600114e8,0x600114f8]:
                        raise ValueError(f'Unverified callback/import in {name}: {hex(pc)} {i.op_str}')
                    calls.add(op.mem.disp)
                if i.mnemonic.startswith('j') or i.mnemonic.startswith('loop'):
                    assert i.operands[0].type==CS_OP_IMM
                    work.append(i.operands[0].imm)
                    if i.mnemonic=='jmp':continue
                work.append(following)
            assert returns and calls
            results.append({'name':name,'rva':hex(start),'reachableInstructions':len(seen),
                            'stdcallPop':pop,'onlyCallSlots':[hex(c) for c in sorted(calls)],
                            'noWin32CallsOrGuestCallbacks':True})
        return {'binary':fingerprint(path),'scopes':results}
    finally:pe.close()
