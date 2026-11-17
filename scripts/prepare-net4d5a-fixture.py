#!/usr/bin/env python3
"""Separate diagnostic components; all existing admission implementations unchanged."""
import argparse,importlib.util,json,re,sys
from pathlib import Path
from modern_inputs import fingerprint
from net2i_profile import scope_sites
ROOT=Path(__file__).resolve().parents[1]
def load(name,path):
 spec=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
def main():
 p=argparse.ArgumentParser(description=__doc__)
 for name in ['game','binary','output']:p.add_argument('--'+name,type=Path,required=True)
 a=p.parse_args();base=load('loading_audit',ROOT/'scripts/prepare-net4d4a-fixture.py');originalLoad=base.load
 def dependencies(name,path):
  m=originalLoad(name,path)
  if name=='frontend':m.SEEDS.update({0x4c5e80,0x4c6080,0x4c63c0,0x4c63f0})
  return m
 base.load=dependencies;base.main()
 path=a.output/'net2h_fixture.h';text=path.read_text()
 for pc in [0x49bb07,0x49bb83]:
  old=f'net1::BarrierCallScope net2i_scope(app,cpu,0x{pc:x});';assert text.count(old)==2
  text=text.replace(old,f'net4d4b::Scope net4d4b_scope(app,cpu,0x{pc:x});')
 text=text.replace('net4d3::admit(app,cpu,','net4d4b::admit(app,cpu,').replace('net4d3::checkpoint(app,cpu,','net4d5a::checkpoint(app,cpu,')
 for fn,sites in [(0x4c5e80,[0x4c5f05,0x4c5f9e]),(0x4c63f0,[0x4c6429,0x4c64c8])]:
  start=text.index(f'inline void Methods::sub_{fn:x}(');end=text.index('\n}\n',start)+3
  body=scope_sites(text[start:end],sites);text=text[:start]+body+text[end:]
 for pc in [0x4a6a10,0x4c6080,0x4c60b2,0x4c5fa3,0x4c64cd,0x4c64d3]:
  anchor=f'    // {pc:08x} ';assert text.count(anchor)==1
  text=text.replace(anchor,f'    net4d5a::checkpoint(app,cpu,0x{pc:x});\n'+anchor)
 # Real redistribution role/owner loop; skips only the separate source/UI component.
 start=text.index('inline void Methods::sub_49bab0(');end=text.index('\n}\n',start)
 body=text[start:end];fragment=body[body.index('    // 0049bab0 '):body.index('    // 0049bac4 ')]+body[body.index('L_0x0049bb8b:'):]
 fragment=fragment.replace('L_0x0049bb8b:\n','',1)
 fragment=re.sub(r'(?<!::)sub_([0-9a-f]+)\(app, cpu\)',r'Methods::sub_\1(app, cpu)',fragment)
 text+='\nnamespace net2h { inline void redistributionFragment(WinApplication* app,x86::CPU& cpu){\n'+fragment+'\n} }\n'
 functions={}
 for f in a.game.glob('nfs3hp.*.cpp'):
  s=f.read_text()
  for m in re.finditer(r'void Application::sub_([0-9a-f]+)\(',s):functions[int(m[1],16)]=s[m.start():s.index('\n}\n',m.end())+3]
 sys.path.insert(0,str(ROOT/'disasm'));import pefile
 pe=pefile.PE(str(a.binary));components=[]
 for name,fn,lo,hi in [('done',0x49acd0,0x49ace0,0x49acef),('scene',0x474ca0,0x474ca4,0x474cb3)]:
  s=functions[fn];fragment=s[s.index(f'    // {lo:08x} '):s.index(f'    // {hi:08x} ')]
  for pc,raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',fragment):
   b=bytes.fromhex(raw);assert pe.get_data(int(pc,16)-0x400000,len(b))==b
  fragment=scope_sites(fragment,[hi-5]).replace('sub_4a6a10(app, cpu)','Methods::sub_4a6a10(app, cpu)')
  text+=f'\nnamespace net2h {{ inline void {name}Fragment(WinApplication* app,x86::CPU& cpu){{\n'+fragment+'\n} }\n'
  components.append({'name':name,'range':[hex(lo),hex(hi)+' exclusive'],'callsite':hex(hi-5),'coverage':'original setup+CALL fragment, not whole caller or outer eligibility guard'})
 path.write_text(text)
 c=a.output/'net4d4a_control.h';s=c.read_text();anchor='  default:assert(false);';assert s.count(anchor)==1
 s=s.replace(anchor,'''  case 12:{const auto before=cpu;cpu.esp-=4;net2h::redistributionFragment(app,cpu);assert(cpu.esp==before.esp);result=cpu.eax;cpu=before;break;}
  case 13:{const auto before=cpu;net2h::doneFragment(app,cpu);assert(cpu.esp==before.esp);cpu=before;break;}
  case 14:{const auto before=cpu;net2h::sceneFragment(app,cpu);assert(cpu.esp==before.esp);cpu=before;break;}
  case 15:result=invoke(0x4c5e80);break;
  case 16:invoke(0x4c63c0);result=invoke(0x4c63f0);break;
'''+anchor);c.write_text(s)
 m=a.output/'evidence.json';d=json.loads(m.read_text());d.update(generatedHeader=fingerprint(path),control=fingerprint(c),wrapper=fingerprint(Path(__file__)),observer=fingerprint(ROOT/'experiments/net4d5a/observer.h'),loadingPolicy=fingerprint(ROOT/'experiments/net4d4b/admission.h'),extraComponents=components,scope='Unchanged D4B policy; separate source/redistribution/config/input functions and caller fragments; not contiguous Loading')
 m.write_text(json.dumps(d,indent=2)+'\n')
if __name__=='__main__':main()
