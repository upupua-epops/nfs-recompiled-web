#!/usr/bin/env python3
"""Extract original/admitted host and client polls and their EA callback.

Bounded harness exits replace outgoing branches only. No production code is
changed. Admitted variants use the production NET-2C profile transformation.
"""
import argparse,json,re,sys,struct,importlib.util
from pathlib import Path
from modern_inputs import verify_generation,require_ignored_destination,fingerprint,LAYOUT

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--game',type=Path,required=True);p.add_argument('--binary',type=Path,required=True);p.add_argument('--output',type=Path,required=True)
    a=p.parse_args();verify_generation(a.game)
    if fingerprint(a.binary)!=LAYOUT['binaries']['nfs3.exe']:p.error('Pinned Modern executable required')
    spec=importlib.util.spec_from_file_location('net2e_adapter',Path(__file__).with_name('prepare-net1-address-profile.py'))
    adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
    out=require_ignored_destination(a.output);functions={};wanted={0x4a6c40,0x4a6650,0x4e7630}
    for source in a.game.glob('nfs3hp.*.cpp'):
        text=source.read_text()
        for addr in wanted:
            marker=f'void Application::sub_{addr:x}('
            start=text.find(marker)
            if start>=0:
                # Actual production observer boundaries in the original callback;
                # no test fabricates a post-publication diagnostic checkpoint.
                callback=adapter.adapt_transition(text,27) if addr==0x4a6c40 else text
                start=callback.index(marker)
                functions[addr]=callback[start:callback.index('\n}\n',start)+3].replace('void Application::','inline void Methods::',1)
    assert set(functions)==wanted
    text=(a.game/'nfs3hp.27.cpp').read_text()
    admitted=adapter.adapt_phase1_admission(text)
    ack15=adapter.adapt_host_ack15_admission(admitted)
    polls={}
    for name,startPc,endPc in [('clientPoll','4a6b87','4a6bb2'),('hostPoll','4a6ab0','4a6b13')]:
        for suffix,source in [('',text),('Admitted',admitted),('Ack15',ack15)]:
            start=source.index(f'L_0x00{startPc}:');end=source.index(f'L_0x00{endPc}:',start)
            poll=source[start:end].removeprefix(f'L_0x00{startPc}:\n').replace('if (cpu.terminate) return;','if (cpu.terminate) return Poll::Terminated;')
            for target,result in [('4a6bf7','Ready'),('4a6b3f','Ready'),('4a6b7a','Pending'),('4a6ab0','Pending'),('4a6bb2','Cancelled'),('4a6c38','Cancelled'),('4a6b74','PeerClosed'),('4a6b38','PeerClosed'),('4a6b13','Deadline')]:
                poll=poll.replace(f'goto L_0x00{target};',f'return Poll::{result};')
            assert set(re.findall(r'goto (L_\w+);',poll)) <= set(re.findall(r'^(L_\w+):',poll,re.M)),name
            polls[name+suffix]=poll
    sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'disasm'));import pefile
    pe=pefile.PE(str(a.binary));actual=struct.unpack('<I',pe.get_data(0x55eccc-pe.OPTIONAL_HEADER.ImageBase,4))[0];assert actual==0x4a6c40
    lines=['#pragma once','#include <lib/winapp.h>','#include "guest.h"','namespace net2b_fixture {','using win32::WinApplication;','enum class Poll {Pending,Ready,Cancelled,Terminated,PeerClosed,Deadline};','struct Methods {']
    lines += [f'static Poll {name}(WinApplication*,x86::CPU&);' for name in polls]
    lines += [f'static void sub_{addr:x}(WinApplication*,x86::CPU&);' for addr in sorted(wanted)]
    lines += ['};']
    for name,poll in polls.items():lines += [f'inline Poll Methods::{name}(WinApplication* app,x86::CPU& cpu){{',poll,'return Poll::Cancelled;','}']
    lines += list(functions.values())+['}']
    out.mkdir();(out/'net2b_transition_fixture.h').write_text('\n'.join(lines)+'\n')
    (out/'evidence.json').write_text(json.dumps({'binary':fingerprint(a.binary),'nativePolls':['4a6b87..4a6bb2','4a6ab0..4a6b13'],'adapter':fingerprint(Path(__file__).with_name('prepare-net1-address-profile.py')),'nativeType4Callback':hex(actual),'scope':'original/admitted bounded polls with real callback; deadline/closed/ready exits, no full barrier return/game/Safari claim'},indent=2)+'\n')
    print(out)
if __name__=='__main__':main()
