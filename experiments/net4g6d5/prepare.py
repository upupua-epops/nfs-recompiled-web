#!/usr/bin/env python3
"""Apply verified, read-only probes to a fresh copy of the G5C profile."""
import argparse
import json
from pathlib import Path
import re
import shutil
import sys

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
sys.path[:0] = [str(ROOT / 'scripts'), str(HERE.parent / 'net4g6d4')]
from prepare import original_bytes, PE_SHA
from prepare_net4g6d5_support import baseline, fingerprint, require_ignored_destination

TARGET = 'U(app->getMemory<U>(0x7d36c8))'
PENDING = 'U(app->getMemory<U>(0x7d36c0))'
POINTS = {
    27: {
        '4a62af': 'if(broadcast)event(app,PC,0,U(cpu.eax),U(cpu.edi));',
        '4a6320': 'if(broadcast)event(app,PC,0,U(cpu.eax),U(cpu.edi));',
        '4a6333': 'if(broadcast)event(app,PC,0,U(cpu.edx));',
        '4a645e': 'if(cpu.ecx==8 && receiveSocket!=~0u)remotePeer=U(cpu.eax);',
    },
    30: {
        '4c64ac': 'if(capture.load()&&net4e12p::enabled.load()){++race;event(app,PC);}',
        '4c4e1b': 'readingAction=true;',
        '4c4e20': 'if(readingAction && cpu.eax)event(app,PC,0,U(cpu.eax));readingAction=false;',
        '4c55d7': f'event(app,PC,0,{TARGET},{PENDING});',
        '4c565d': 'event(app,PC,0,U(cpu.eax));',
        '4c5672': f'event(app,PC,0,{TARGET},{PENDING});',
        '4c56c7': f'event(app,PC,0,{TARGET},{PENDING},U(cpu.eax),U(cpu.edx));',
        '4c56cc': f'event(app,PC,0,{TARGET},{PENDING},U(cpu.eax));',
        '4c5b34': f'markRemote(app,PC,{TARGET},{PENDING});',
        '4c5b47': 'event(app,PC,0,U(cpu.eax),remotePeer);',
        '4c5b67': 'markRemote(app,PC,U(app->getMemory<U>(cpu.esi+8)),0);',
        '4c5b79': f'if(remote)event(app,PC,remote,{TARGET},{PENDING});',
    },
    42: {
        '4f6751': 'remote=0;remotePeer=~0u;receiveSocket=U(app->getMemory<U>(cpu.esi+0x48));',
        '4f6769': 'if(remote)event(app,PC,remote,U(cpu.eax),U(app->getMemory<U>(cpu.esp+8)));',
        '4f676e': 'if(remote)event(app,PC,remote,U(cpu.eax));',
        '4f6775': 'remote=0;remotePeer=~0u;receiveSocket=~0u;',
        '4f704c': 'if(broadcast && uint16_t(app->getMemory<uint16_t>(cpu.esi+6)))event(app,PC,0,U(cpu.esi),U(app->getMemory<U>(cpu.ebp+0x48)),uint16_t(app->getMemory<uint16_t>(cpu.esi+6)),U(app->getMemory<U>(cpu.esi+8)));',
        '4f70d6': 'beforeSend(app,U(cpu.esi),U(cpu.eax),U(cpu.edi),U(cpu.edx),PC);',
        '4f70db': 'sendResult(app,PC,int32_t(cpu.eax));',
        '4f70e7': 'error(app,PC,U(cpu.eax));',
        '4f7158': 'if(send.id)event(app,PC,send.id,U(cpu.esi),send.socket,uint16_t(app->getMemory<uint16_t>(cpu.esi+6)),U(cpu.ecx));',
        '4f67e9': 'beforeSend(app,U(cpu.ebx),U(cpu.eax),uint16_t(app->getMemory<uint16_t>(cpu.ebx+6)),U(cpu.ecx),PC);',
        '4f67ee': 'sendResult(app,PC,int32_t(cpu.eax));',
        '4f67fa': 'error(app,PC,U(cpu.eax));',
        '4f680d': 'if(send.id)event(app,PC,send.id,U(cpu.ebx),send.socket,0);',
        '4f683d': 'pending(app,PC,U(cpu.ebx));',
    },
}

def original_call_scope(text, pc, scope):
    pattern = rf'(^    // 00{pc} [^\n]*\n(?:    cpu.ip = [^\n]*\n)?    cpu.esp -= 4;\n    (?:sub_4a60e0\(app, cpu\)|app->dynamic_call\(cpu.ip, cpu\));\n    if \(cpu.terminate\) return;\n)'
    result, count = re.subn(pattern, lambda m: '    { '+scope+';\n'+m[1]+'    }\n', text, flags=re.M)
    assert count == 1, pc
    return result


def derive(source, output, binary):
    info = baseline.verify(source)
    assert fingerprint(binary)['sha256'] == PE_SHA
    image = binary.read_bytes()
    out = require_ignored_destination(output)
    shutil.copytree(source, out)
    checked = {}
    for part, points in POINTS.items():
        path = out / f'nfs3hp.{part}.cpp'
        text = path.read_text()
        scopes = {'4c566d', '4c5b53', '4c5b2e', '4c5b5f'} if part==30 else {'4f67d3','4f6843','4f6819'} if part==42 else set()
        for pc in points.keys() | scopes:
            match, = list(re.finditer(rf'^    // 00{pc}  ([0-9a-f]+) ', text, re.M))
            raw = bytes.fromhex(match[1])
            assert raw == original_bytes(image,int(pc,16),len(raw)), pc
            checked[pc] = raw.hex()
            if pc in points:
                line = re.sub(r'\bPC\b','0x'+pc,points[pc])
                text = text[:match.start()]+'    { using namespace net4g6d5; '+line+' }\n'+text[match.start():]
        for pc in sorted(scopes):
            guard = 'net4g6d5::Broadcast witness'+'(app,0x'+pc+')' if pc in ('4c566d','4c5b53') else 'net4e12p::CsSite witness(0x'+pc+')'
            text = original_call_scope(text,pc,guard)
        if part == 42:
            text += '''
extern "C" EMSCRIPTEN_KEEPALIVE const char* nfs_net4g6d5_snapshot() {
    static std::string value;
    value=net4g6d5::snapshot();
    return value.c_str();
}
extern "C" EMSCRIPTEN_KEEPALIVE void nfs_net4g6d5_disable() {net4g6d5::capture=false;}
'''
        path.write_text('#include "net4g6d5/witness.h"\n'+text)
        info['files'][path.name]=fingerprint(path)
    info['net4g6d5']={'scope':'passive Pause / provider send', 'pe':PE_SHA,'checked':checked,
                      'sources':{p.name:fingerprint(p) for p in (HERE/'witness.h',Path(__file__),HERE/'prepare_net4g6d5_support.py')}}
    (out/'evidence.json').write_text(json.dumps(info,indent=2)+'\n')
    baseline.verify(out)


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source',type=Path)
    parser.add_argument('output',type=Path)
    parser.add_argument('binary',type=Path)
    a=parser.parse_args()
    derive(a.source,a.output,a.binary)
