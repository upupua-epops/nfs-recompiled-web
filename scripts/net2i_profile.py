"""Pinned NET-2I call scopes and pending hooks, never an x86 return-PC patch."""
import struct
import re

SITES = {
    21: [0x474cae],
    25: [0x49acb1, 0x49acc0, 0x49bb07, 0x49bb83, 0x49bc3b, 0x49bc5c, 0x49acea],
    30: [0x4c5f05, 0x4c5f9e, 0x4c6429, 0x4c64c8],
}
CONTINUE_SITES = [0x4c588d, 0x4c59f0, 0x4c58af, 0x4c5a0c]


def scope_sites(text, sites, runtime8=False, continue_admission=False, finish_admission=False, summary_admission=False):
    if 'NET-2I audited callsite' in text:
        raise ValueError('NET-2I call scopes already present')
    for pc in sites:
        raw = (b'\xe8'+struct.pack('<i', 0x4a6a10-pc-5)).hex()
        anchor = (f'    // {pc:08x}  {raw}             -call 0x4a6a10\n'
                  '    cpu.esp -= 4;\n    sub_4a6a10(app, cpu);\n'
                  '    if (cpu.terminate) return;')
        if text.count(anchor) != 1:
            raise ValueError(f'Changed audited NET-2I CALL {pc:x}')
        kind = (',net1::barriers::CallKind::Summary33' if summary_admission and pc==0x44e4f4 else
                ',net1::barriers::CallKind::Finish' if finish_admission and pc==0x4c556e else
                ',net1::barriers::CallKind::Continue' if continue_admission and pc in CONTINUE_SITES else
                ',net1::barriers::CallKind::Runtime8' if runtime8 and pc==0x4c56c7 else '')
        text = text.replace(anchor,
            f'    {{ // NET-2I audited callsite 0x{pc:x}\n'
            f'    net1::BarrierCallScope net2i_scope(app,cpu,0x{pc:x}'+kind+');\n'
            + anchor + '\n    } // NET-2I audited callsite')
    return text


def summary_calls(text):
    text=scope_sites(text,[0x44e4f4],summary_admission=True)
    for pc in [0x44e510,0x44e600,0x44e4f9,0x44e540]:
        anchor=f'    // {pc:08x} '
        if text.count(anchor)!=1:raise ValueError(f'Changed NET-2S UI milestone {pc:x}')
        text=text.replace(anchor,f'    net1::barriers::summaryCheckpoint(app,cpu,0x{pc:x});\n'+anchor)
    return '#include "guest.h"\n'+text


def scope_calls(text, part, runtime8=False, continue_admission=False, finish_admission=False):
    if continue_admission and not runtime8:raise ValueError('Continue requires the Runtime8 experimental profile')
    if finish_admission and not continue_admission:raise ValueError('Finish requires the Continue experimental profile')
    text = scope_sites(text, SITES[part]+([0x4c56c7] if runtime8 and part==30 else [])+
                       (CONTINUE_SITES if continue_admission and part==30 else [])+
                       ([0x4c556e] if finish_admission and part==30 else []),runtime8,continue_admission,finish_admission)
    if runtime8 and part==30:
        for pc in [0x4c56cc,0x4c56dd,0x4c56ef,0x4c4dc4]:
            anchor=f'    // {pc:08x} '
            if text.count(anchor)!=1:raise ValueError(f'Changed NET-2K continuation {pc:x}')
            text=text.replace(anchor,f'    net1::postRuntime8Checkpoint(app,cpu,0x{pc:x});\n'+anchor)
    if continue_admission and part==30:
        for pc in [0x4c58b4,0x4c5a11,0x4c4c37]:
            anchor=f'    // {pc:08x} '
            if text.count(anchor)!=1:raise ValueError(f'Changed NET-2M continuation {pc:x}')
            text=text.replace(anchor,f'    net1::postContinueCheckpoint(app,cpu,0x{pc:x});\n'+anchor)
    if finish_admission and part==30:
        for pc in [0x4c5573,0x4c559d]:
            anchor=f'    // {pc:08x} '
            if text.count(anchor)!=1:raise ValueError(f'Changed NET-2P continuation {pc:x}')
            text=text.replace(anchor,f'    net1::postFinishCheckpoint(app,cpu,0x{pc:x});\n'+anchor)
    return ('' if text.startswith('#include "guest.h"\n') else '#include "guest.h"\n')+text


def pending_hooks(text):
    if 'net1::barrierAdmission(' in text:
        raise ValueError('NET-2I pending hooks already present')
    if 'net1::phase1Admission(' in text or 'net1::hostAck15Admission(' in text:
        raise ValueError('Common and per-ID policies must not be stacked')
    for pc, raw in [(0x4a6ab0, '8d1436'), (0x4a6b87, 'a19a227a00')]:
        anchor = f'    // {pc:08x}  {raw} '
        if text.count(anchor) != 1:
            raise ValueError(f'Changed NET-2I pending instruction {pc:x}')
        text = text.replace(anchor, f'    net1::barrierAdmission(app,cpu,0x{pc:x});\n'+anchor)
    for pc in [0x4a6a10,0x4a6c40,0x4a6c8b,0x4a6ccd,0x4a6b60,0x4a6b67,
               0x4a6b13,0x4a6af9,0x4a6ad8,0x4a6bd5,0x4a6bb2,0x4a6c19,0x4a6c38]:
        anchor = f'    // {pc:08x} '
        if text.count(anchor)!=1:
            raise ValueError(f'Changed NET-2I milestone {pc:x}')
        text=text.replace(anchor,f'    net1::barrierCheckpoint(app,cpu,0x{pc:x});\n'+anchor)
    return ('' if text.startswith('#include "guest.h"\n') else '#include "guest.h"\n')+text
