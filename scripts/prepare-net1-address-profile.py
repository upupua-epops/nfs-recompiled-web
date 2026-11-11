#!/usr/bin/env python3
"""Derive a NET-1-only address ABI adapter; never edit the verified translation.

The pinned image's 4f76bb call reaches the ioctlsocket thunk with only one
argument. Redirect that call to its existing inet_addr thunk, retaining the
original import table and all other instructions. Optional bounded observations
are confined to the address dialog callback.
"""
import argparse
import json
from pathlib import Path
from modern_inputs import fingerprint, require_ignored_destination, verify_generation


def adapt_converter(text):
    start = text.index('void Application::sub_4f7670(')
    end = text.index('\n}\n', start) + 3
    body = text[start:end]
    anchor = ('    // 004f76bb  e83cc70300             -call 0x533dfc\n'
              '    cpu.esp -= 4;\n    sub_533dfc(app, cpu);')
    if body.count(anchor) != 1:
        raise ValueError('Pinned address conversion call changed')
    replacement = anchor.replace('    sub_533dfc(app, cpu);',
        '    // NET-1 ABI adapter: one string argument -> actual inet_addr thunk.\n'
        '    sub_533df0(app, cpu);')
    return text[:start] + body.replace(anchor, replacement) + text[end:]


def adapt_socket_setup(text):
    start=text.index('void Application::sub_4f6510(')
    end=text.index('\n}\n',start)+3
    body=text[start:end]
    anchor=('    // 004f652b  e820d90300             -call 0x533e50\n'
            '    cpu.esp -= 4;\n    sub_533e50(app, cpu);')
    if body.count(anchor)!=1:raise ValueError('Pinned socket ioctl call changed')
    replacement=anchor.replace('    sub_533e50(app, cpu);',
        '    // NET-1 ABI adapter: socket, FIONBIO, pointer -> actual ioctlsocket thunk.\n'
        '    sub_533dfc(app, cpu);')
    return text[:start]+body.replace(anchor,replacement)+text[end:]


def adapt_callback(text):
    start = text.index('void Application::sub_43f680(')
    end = text.index('\n}\n', start) + 3
    body = text[start:end]
    pcs = [0x43f680, 0x43f693, 0x43f69f, 0x43f6e2, 0x43f6e7,
           0x43f6eb, 0x43f6f0, 0x43f6f3, 0x43f6f8, 0x43f709, 0x43f711]
    for pc in pcs:
        marker = f'    // {pc:08x}  '
        if body.count(marker) != 1:
            raise ValueError(f'Changed callback anchor: {pc:x}')
        body = body.replace(marker, f'    net1::addressCheckpoint(app,cpu,0x{pc:x});\n' + marker)
    return '#include "guest.h"\n' + text[:start] + body + text[end:]


def adapt_join(text, part):
    # Read-only boundaries: distinguish init, connect, cancellation, negotiation.
    pcs = ([0x49e800, 0x49e876, 0x49e88b, 0x49e8b7, 0x49e8dc,
            0x49e914, 0x49e91f, 0x49e965, 0x49e970, 0x49e986, 0x49e9bd, 0x49e9c2]
           if part == 25 else
           [0x4f6490, 0x4f64a4, 0x4f64ed, 0x4f6e91, 0x4f6e96, 0x4f6eb2,
            0x4f6ec6, 0x4f6ecb, 0x4f6f2e, 0x4f6fec, 0x4f701a])
    for pc in pcs:
        marker = f'    // {pc:08x}  '
        if text.count(marker) != 1:
            raise ValueError(f'Changed join anchor: {pc:x}')
        text = text.replace(marker, f'    net1::joinCheckpoint(app,cpu,0x{pc:x});\n' + marker)
    return '#include "guest.h"\n' + text


def adapt_receive(text, part):
    # Native receive worker, frame peek/consume, EA session-state publication.
    pcs = {42: [0x4f68c0,0x4f6a1e,0x4f6a23,0x4f6a9d,0x4f6c36,
                0x4f6640,0x4f667f,0x4f6700,0x4f6746,0x4f6751,0x4f676e,
                0x4f752b],
           27: [0x4a6440,0x4a645e,0x4a68d0,0x4a692c,0x4a6ce0,0x4a6df0],49: [0x5126f0]}[part]
    for pc in pcs:
        marker=f'    // {pc:08x}  '
        if text.count(marker)!=1:raise ValueError(f'Changed receive anchor: {pc:x}')
        text=text.replace(marker,f'    net1::receiveCheckpoint(app,cpu,0x{pc:x});\n'+marker)
    return ('' if text.startswith('#include "guest.h"\n') else '#include "guest.h"\n')+text


def adapt_join_admission(text):
    marker='    // 0049e929  e8827c0000             -call 0x4a65b0\n'
    if text.count(marker)!=1:raise ValueError('Pinned native join wait changed')
    return text.replace(marker,'    net1::joinAdmission(app,cpu);\n'+marker)


def adapt_lobby(text, part):
    # Passive NET-2A boundaries. Original bytes, arguments and instructions stay.
    anchors = {
        25: {0x49b2b0:'51',0x49b306:'c3',0x49b310:'51',0x49b3de:'c3',
             0x49b3c8:'c3',0x49a8d0:'c3',0x49aa73:'c3',0x49ab52:'c3',
             0x49b0e5:'e83670fbff',0x49af9e:'68ffffff00',0x49afd5:'68ffffff00',0x49b2a7:'c3'},
        26: {0x49ec69:'c3',0x49edae:'c3'},
        27: {0x4a60e0:'51',0x4a68d0:'51',0x4a68cc:'c3',0x4a69be:'c3'},
    }[part]
    for pc, code in anchors.items():
        marker=f'    // {pc:08x}  {code} '
        if text.count(marker)!=1:raise ValueError(f'Changed lobby instruction anchor: {pc:x}')
        text=text.replace(marker,f'    net1::lobbyCheckpoint(app,cpu,0x{pc:x});\n'+marker)
    return ('' if text.startswith('#include "guest.h"\n') else '#include "guest.h"\n')+text


def adapt_transition(text, part):
    anchors={
        18:{0x4612e5:'e9e8000000',0x461301:'e9cc000000'},
        25:{0x49ac7f:'66833dda227a0000',0x49acb1:'e85abd0000',0x49acc0:'e84bbd0000',
            0x49acc5:'b801000000',0x49acd0:'53',0x49acea:'e821bd0000',0x49acef:'31c9',0x49bab0:'53',0x49bc70:'c3'},
        27:{0x4a6a10:'53',0x4a6ab0:'8d1436',0x4a6b87:'a19a227a00',0x4a6c38:'89ec',
            0x4a60e0:'51',0x4a645e:'ff148dbcec5500',0x4a6c40:'51',0x4a6c8b:'eb46',0x4a6ccd:'a1b8ec5500',0x4a6cdd:'c3'},
        30:{0x4c55a0:'53'},
        42:{0x4f6a1e:'e8fdd30300',0x4f6a23:'83f8ff',0x4f6640:'53',0x4f667f:'89c3',0x4f676e:'89842404040000'},
    }[part]
    for pc,code in anchors.items():
        marker=f'    // {pc:08x}  {code} '
        if text.count(marker)!=1:raise ValueError(f'Changed transition anchor: {pc:x}')
        text=text.replace(marker,f'    net1::transitionCheckpoint(app,cpu,0x{pc:x});\n'+marker)
    return ('' if text.startswith('#include "guest.h"\n') else '#include "guest.h"\n')+text


def adapt_phase1_admission(text):
    # Not a global barrier scheduler: only original phase-1 pending PCs.
    for pc,code in [(0x4a6ab0,'8d1436'),(0x4a6b87,'a19a227a00')]:
        marker=f'    // {pc:08x}  {code} '
        if text.count(marker)!=1:raise ValueError(f'Changed phase-1 pending anchor: {pc:x}')
        text=text.replace(marker,f'    net1::phase1Admission(app,cpu,0x{pc:x});\n'+marker)
    return ('' if text.startswith('#include "guest.h"\n') else '#include "guest.h"\n')+text


def adapt_host_ack15_admission(text):
    # Host pending PC only; runtime guards require HOST / expected exactly 15.
    marker='    // 004a6ab0  8d1436 '
    if text.count(marker)!=1:raise ValueError('Changed host ACK-15 pending anchor')
    text=text.replace(marker,'    net1::hostAck15Admission(app,cpu,0x4a6ab0);\n'+marker)
    return ('' if text.startswith('#include "guest.h"\n') else '#include "guest.h"\n')+text


def verify(directory):
    info = json.loads((directory / 'evidence.json').read_text())
    verify_generation(Path(info['source']))
    if info['adapter'] != fingerprint(Path(__file__)):
        raise ValueError('NET-1 address adapter changed; regenerate into a new directory')
    if info.get('commonBarrierAdmission') and info.get('commonBarrierAdapter') != fingerprint(Path(__file__).with_name('net2i_profile.py')):
        raise ValueError('NET-2I scope generator changed; use a new ignored profile')
    if {p.name for p in directory.glob('*.cpp')} != set(info['files']):
        raise ValueError('Unexpected source in NET-1 address profile')
    for name, digest in info['files'].items():
        if fingerprint(directory / name) != digest:
            raise ValueError('NET-1 address source changed: ' + name)
    return info


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--game', type=Path)
    p.add_argument('--output', type=Path)
    p.add_argument('--trace', action='store_true')
    p.add_argument('--join-trace', action='store_true')
    p.add_argument('--socket-abi', action='store_true')
    p.add_argument('--receive-trace', action='store_true')
    p.add_argument('--join-admission', action='store_true')
    p.add_argument('--lobby-trace', action='store_true', help='Passive NET-2A record/state/UI observations')
    p.add_argument('--transition-trace', action='store_true', help='Passive NET-2B start/barrier/VM observations')
    p.add_argument('--phase1-admission', action='store_true', help='NET-2C opt-in admission at verified phase-1 pending PCs')
    p.add_argument('--host-ack15-admission', action='store_true', help='NET-2E opt-in HOST-only pending ACK 15 admission')
    p.add_argument('--common-barrier-admission', action='store_true', help='NET-2I audited startup call scopes; two pending PCs only')
    p.add_argument('--runtime8-admission', action='store_true', help='NET-2K opt-in 4c56c7 CALL (30,8) only')
    p.add_argument('--continue-admission', action='store_true', help='NET-2M four audited Continue CALLs (20,9)/(20,1) only')
    p.add_argument('--finish7-admission', action='store_true', help='NET-2R HOST/CLIENT teardown CALL 4c556e (120,7)')
    p.add_argument('--summary33-admission', action='store_true', help='NET-2S HOST-only original exit CALL 44e4f4 (40,33)')
    p.add_argument('--verify', type=Path)
    a = p.parse_args()
    if a.summary33_admission and not a.finish7_admission:
        p.error('--summary33-admission requires --finish7-admission')
    if a.finish7_admission and not a.continue_admission:
        p.error('--finish7-admission requires --continue-admission')
    if a.continue_admission and not a.runtime8_admission:
        p.error('--continue-admission requires --runtime8-admission')
    if a.runtime8_admission and not a.common_barrier_admission:
        p.error('--runtime8-admission requires --common-barrier-admission')
    if a.common_barrier_admission and (a.phase1_admission or a.host_ack15_admission):
        p.error('Common and per-ID admission policies are mutually exclusive')
    if a.verify:
        verify(a.verify)
        return
    if not a.game or not a.output:
        p.error('--game and --output required')
    verify_generation(a.game)
    thunks = (a.game / 'nfs3hp.61.cpp').read_text()
    for anchor in ('// 00533df0  ff258c465300', '// 00533dfc  ff2594465300'):
        if thunks.count(anchor) != 1:
            raise ValueError('Pinned Winsock thunk changed: ' + anchor)
    constructor = (a.game / 'nfs3hp.cpp').read_text()
    for anchor in ('registerMethod(0x00400a85, {"<wsock32>inet_addr"',
                   'registerMethod(0x00400a87, {"<wsock32>ioctlsocket"'):
        if constructor.count(anchor) != 1:
            raise ValueError('Pinned Winsock registration changed')
    out = require_ignored_destination(a.output)
    inputs = {'nfs3hp.42.cpp': adapt_converter}
    if a.trace:
        inputs['nfs3hp.11.cpp'] = adapt_callback
    texts = {name: transform((a.game / name).read_text()) for name, transform in inputs.items()}
    if a.socket_abi:
        for anchor in ('// 00533e50  ff25cc465300','// 00533dfc  ff2594465300'):
            if thunks.count(anchor)!=1:raise ValueError('Pinned socket setup thunk changed')
        texts['nfs3hp.42.cpp']=adapt_socket_setup(texts['nfs3hp.42.cpp'])
    if a.join_trace:
        texts['nfs3hp.25.cpp'] = adapt_join((a.game/'nfs3hp.25.cpp').read_text(),25)
        texts['nfs3hp.42.cpp'] = adapt_join(texts['nfs3hp.42.cpp'],42)
    if a.receive_trace:
        for part in [42,27,49]:
            name=f'nfs3hp.{part}.cpp'
            texts[name]=adapt_receive(texts.get(name,(a.game/name).read_text()),part)
    if a.join_admission:
        name='nfs3hp.25.cpp';text=adapt_join_admission(texts.get(name,(a.game/name).read_text()))
        texts[name]=('' if text.startswith('#include "guest.h"\n') else '#include "guest.h"\n')+text
    if a.lobby_trace:
        for part in [25,26,27]:
            name=f'nfs3hp.{part}.cpp'
            texts[name]=adapt_lobby(texts.get(name,(a.game/name).read_text()),part)
    if a.transition_trace:
        for part in [18,25,27,30,42]:
            name=f'nfs3hp.{part}.cpp'
            texts[name]=adapt_transition(texts.get(name,(a.game/name).read_text()),part)
    if a.phase1_admission:
        name='nfs3hp.27.cpp'
        texts[name]=adapt_phase1_admission(texts.get(name,(a.game/name).read_text()))
    if a.host_ack15_admission:
        name='nfs3hp.27.cpp'
        texts[name]=adapt_host_ack15_admission(texts.get(name,(a.game/name).read_text()))
    if a.common_barrier_admission:
        from net2i_profile import SITES, scope_calls, pending_hooks
        for part in SITES:
            name=f'nfs3hp.{part}.cpp'
            texts[name]=scope_calls(texts.get(name,(a.game/name).read_text()),part,a.runtime8_admission,a.continue_admission,a.finish7_admission)
        name='nfs3hp.27.cpp'
        texts[name]=pending_hooks(texts.get(name,(a.game/name).read_text()))
        if a.summary33_admission:
            from net2i_profile import summary_calls
            name='nfs3hp.15.cpp';texts[name]=summary_calls((a.game/name).read_text())
    out.mkdir()
    for name, text in texts.items():
        (out / name).write_text(text)
    info = {'scope': 'NET-1-only address ABI correction; original IAT and reference translation unchanged',
            'source': str(a.game.resolve()), 'adapter': fingerprint(Path(__file__)),
            'before': {name: fingerprint(a.game / name) for name in texts},
            'files': {name: fingerprint(out / name) for name in texts}, 'trace': a.trace,'joinTrace':a.join_trace,'socketAbi':a.socket_abi,'receiveTrace':a.receive_trace,'joinAdmission':a.join_admission,'lobbyTrace':a.lobby_trace,'transitionTrace':a.transition_trace,'phase1Admission':a.phase1_admission,'hostAck15Admission':a.host_ack15_admission,
            'callsite': '4f76bb', 'originalThunk': '533dfc -> IAT534694 ioctlsocket (three args)',
            'adaptedThunk': '533df0 -> IAT53468c inet_addr (one arg)'}
    if a.common_barrier_admission:
        info.update(commonBarrierAdmission=True,
            commonBarrierAdapter=fingerprint(Path(__file__).with_name('net2i_profile.py')),
            barrierCallsites=[hex(pc) for sites in SITES.values() for pc in sites])
        if a.runtime8_admission:
            info.update(runtime8Admission=True,runtime8Callsite='0x4c56c7',runtime8Arguments=[30,8])
        if a.continue_admission:
            from net2i_profile import CONTINUE_SITES
            info.update(continueAdmission=True,continueCallsites=[hex(pc) for pc in CONTINUE_SITES],
                        continueArguments=[[20,9],[20,1]])
        if a.finish7_admission:
            info.update(finish7Admission=True,finish7Callsite='0x4c556e',finish7Arguments=[120,7],finish7Role='HOST/CLIENT',barrierOutcomeSchema=5)
        if a.summary33_admission:
            info.update(summary33Admission=True,summary33Callsite='0x44e4f4',summary33Arguments=[40,33],summary33Role='HOST-only',barrierOutcomeSchema=6)
    (out / 'evidence.json').write_text(json.dumps(info, indent=2) + '\n')
    print(out)


if __name__ == '__main__':
    main()
