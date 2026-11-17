#!/usr/bin/env python3
"""Harness-only Runtime8 preparation through original frontend callbacks."""
import argparse,importlib.util,json
from pathlib import Path
from modern_inputs import fingerprint
ROOT=Path(__file__).resolve().parents[1]
def load(name,path):
 spec=importlib.util.spec_from_file_location(name,path);m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);return m
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__)
 for key in ['game','binary','output']:p.add_argument('--'+key,type=Path,required=True)
 a=p.parse_args();audit=load('component_audit',ROOT/'scripts/prepare-net4d5a-fixture.py');old=audit.load
 def dependencies(name,path):
  m=old(name,path)
  if name=='loading_audit':
   inner=m.load
   def frontend(n,p):
    v=inner(n,p)
    if n=='frontend':v.SEEDS.update({0x4c55a0,0x4c5b00,0x4c6970,0x4c69a0,0x440730})
    return v
   m.load=frontend
  return m
 audit.load=dependencies;audit.main()
 h=a.output/'net2h_fixture.h';s=h.read_text()
 for pc in [0x49bb07,0x49bb83,0x49bc3b,0x49bc5c,0x49acea,0x474cae,0x4c5f05,0x4c5f9e,0x4c6429,0x4c64c8]:
  old=f'net4d4b::Scope net4d4b_scope(app,cpu,0x{pc:x});' if pc in [0x49bb07,0x49bb83] else f'net1::BarrierCallScope net2i_scope(app,cpu,0x{pc:x});'
  assert old in s;s=s.replace(old,f'net4d5b::Scope net4d5b_scope(app,cpu,0x{pc:x});')
 # Preserve actual Runtime8 scope; no handoff policy is added or replaced.
 from net2i_profile import scope_sites
 lo=s.index('inline void Methods::sub_4c55a0(');hi=s.index('\n}\n',lo)+3;b=s[lo:hi].replace('Methods::sub_4a6a10(app, cpu)','sub_4a6a10(app, cpu)')
 b=scope_sites(b,[0x4c56c7],runtime8=True).replace('    sub_4a6a10(app, cpu)','    Methods::sub_4a6a10(app, cpu)');s=s[:lo]+b+s[hi:]
 s=s.replace('net4d4b::admit(app,cpu,','net4d5b::admit(app,cpu,').replace('net4d5a::checkpoint(app,cpu,','net4d5btest::checkpoint(app,cpu,');h.write_text(s)
 c=a.output/'net4d4a_control.h';s=c.read_text();anchor='  default:assert(false);';assert s.count(anchor)==1
 s=s.replace(anchor,'''  case 17:{invoke(0x4c63c0);invoke(0x4c63f0);result=invoke(0x4c55a0,1);
   std::fprintf(stderr,"NET4E1-STATE result=%u pending=%u target=%u consumed=%u produced=%u paused=%u mode=%u submode=%u\\n",result,U(app->getMemory<U>(0x7d36c0)),U(app->getMemory<U>(0x7d36c8)),U(app->getMemory<U>(0x7d5714)),U(app->getMemory<U>(0x7d5718)),U(app->getMemory<U>(0x7d36a0)),U(app->getMemory<U>(0x6fd3b0)),U(app->getMemory<U>(0x6fd3a0)));break;}
'''+anchor);c.write_text(s)
 # Select the genuine TCP button through the parsed original connect menu.
 s=c.read_text();anchor='  default:assert(false);';assert s.count(anchor)==1
 s=s.replace(anchor,'''  case 18:{assert(invoke(0x449510,0x537d1c,1)==1);
   const U tcp=invoke(0x442a40,0x6040d0,0x537904);assert(tcp&&win32::MemMap::containsRange(tcp,0xbc));
   invoke(0x440730,tcp);const U mode=app->getMemory<U>(0x6fd3b0);
   std::fprintf(stderr,"NET4E2-PREPARATION tcp=%u mode=%u\\n",tcp,mode);
   assert(invoke(0x449510,0x537944,1)==1);net4d1b::readyButton=invoke(0x442a40,0x6040d0,0x53a9cc);
   result=mode;break;}
'''+anchor);c.write_text(s)
 m=a.output/'evidence.json';d=json.loads(m.read_text());d.update(generatedHeader=fingerprint(h),control=fingerprint(c),wrapper=fingerprint(Path(__file__)),commonPolicy=fingerprint(ROOT/'experiments/net4d5b/admission.h'),scope='Original input initialization + whole pause coordination once; not world/input producer or physical Esc');m.write_text(json.dumps(d,indent=2)+'\n')
