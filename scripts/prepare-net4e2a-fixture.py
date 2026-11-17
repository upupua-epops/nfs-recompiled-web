#!/usr/bin/env python3
"""Separate native Runtime8 bootstrap diagnostic; no admission changes."""
import argparse,hashlib,json,re,sys
from pathlib import Path
from modern_inputs import fingerprint
ROOT=Path(__file__).resolve().parents[1]
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--include-loading-ui',action='store_true')
 for n in ['game','binary','output']:p.add_argument('--'+n,type=Path,required=True)
 a=p.parse_args()
 sys.path.insert(0,str(ROOT/'disasm'));import pefile
 assert hashlib.sha256(a.binary.read_bytes()).hexdigest()=='240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6'
 pe=pefile.PE(str(a.binary))
 callbacks=[int.from_bytes(pe.get_data(slot-0x400000,4),'little') for slot in range(0x554e34,0x554e48,4)]
 source=(ROOT/'scripts/prepare-net4e2-fixture.py').read_text()
 old='0x4c69a0,0x440730}'
 assert source.count(old)==1
 source=source.replace(old,'0x4c69a0,0x440730,0x41d7e4,0x42dcb0,0x42dd00,0x42dc20,0x49acd0,0x4c61e0,0x4c66a0,0x4c67a0,'+','.join(hex(p) for p in callbacks+([0x444be0] if a.include_loading_ui else []))+'}')
 argv=sys.argv[:];sys.argv=[v for v in argv if v!='--include-loading-ui']
 try:exec(compile(source,str(ROOT/'scripts/prepare-net4e2-fixture.py'),'exec'),{'__name__':'__main__','__file__':str(ROOT/'scripts/prepare-net4e2-fixture.py')})
 finally:sys.argv=argv
 functions={}
 for file in a.game.glob('nfs3hp.*.cpp'):
  s=file.read_text()
  for m in re.finditer(r'void Application::sub_([0-9a-f]+)\(',s):functions[int(m[1],16)]=s[m.start():s.index('\n}\n',m.end())+3]
 # Exact original CreateThread caller setup, including its real output descriptor.
 s=functions[0x4b5c00];fragment=s[s.index('    // 004b5d44 '):s.index('    // 004b5d5f ')]
 instructions=re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',fragment)
 for pc,raw in instructions:
  b=bytes.fromhex(raw);assert pe.get_data(int(pc,16)-0x400000,len(b))==b
 fragment=fragment.replace('sub_4df7a0(app, cpu)','Methods::sub_4df7a0(app, cpu)')
 h=a.output/'net2h_fixture.h';s=h.read_text()
 s+='\nnamespace net2h { inline void originalInputWorkerStart(WinApplication* app,x86::CPU& cpu){\n'+fragment+'\n} }\n'
 for pc in [0x41d7e4,0x48f550,0x48fa10,0x4c65f3,0x4c6797,0x4c682d,0x4c56c7]:
  anchor=f'    // {pc:08x} ';assert s.count(anchor)==1
  s=s.replace(anchor,f'    net4e2a::observe(app,cpu,0x{pc:x});\n'+anchor)
 h.write_text(s)
 c=a.output/'net4d4a_control.h';s=c.read_text();anchor='  default:assert(false);';assert s.count(anchor)==1
 s=s.replace(anchor,'''  case 19:{const auto before=cpu;net2h::originalInputWorkerStart(app,cpu);assert(cpu.esp==before.esp);result=cpu.eax;cpu=before;break;}
  case 21:net4e2a::sample(app,cpu);result=0;break;
  case 22:result=invoke(0x49acd0);break;
'''+anchor);c.write_text(s)
 m=a.output/'evidence.json';d=json.loads(m.read_text());d.update(generatedHeader=fingerprint(h),control=fingerprint(c),wrapper=fingerprint(Path(__file__)),loadingUiIncluded=a.include_loading_ui,inputWorkerCaller={'range':['0x4b5d44','0x4b5d5f exclusive'],'instructions':instructions},scope='Native input producer bootstrap components; no admission change, cursor writes or claim of a complete world');m.write_text(json.dumps(d,indent=2)+'\n')
