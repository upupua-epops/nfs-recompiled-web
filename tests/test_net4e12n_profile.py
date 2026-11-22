"""Opt-in HOST Client-Server menu policy: source provenance, narrow scope and isolation."""
import hashlib,importlib.util,json,os,re,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('menu_profile',ROOT/'scripts/prepare-net4e12n-profile.py');profile=importlib.util.module_from_spec(spec);spec.loader.exec_module(profile)
class MenuPolicy(unittest.TestCase):
 def test_profile_native_instructions_unchanged(self):
  folder=ROOT/os.environ.get('NET4E12N_TEST_PROFILE','build/net4g4c-n-profile-v1');info=profile.verify(folder)
  old=ROOT/'build/net4e12l-runtime8-profile-v1'
  for name in info['files']:
   s=(folder/name).read_text()
   if name in ['nfs3hp.27.cpp','nfs3hp.30.cpp']:
    s=s.removeprefix(profile.PREFIX).replace('net4e12n::pendingAdmission','net4e12c::pendingAdmission').replace('net4e12n::checkpoint','net4e12c::checkpoint')
    if name.endswith('.30.cpp'):
     s=s.replace('    net4e12c::checkpoint(app,cpu,0x4c58d1);\n','')
     s,n=re.subn(r'    \{ net4e12n::Scope net4e12n_scope\(app,cpu,0x(?:4c594c|4c58cc)\);\n(    // [^\n]+\n    cpu.esp -= 4;\n    sub_4a6a10\(app, cpu\);\n    if \(cpu.terminate\) return;\n)    \}\n',r'\1',s);self.assertEqual(n,2)
   self.assertEqual(s,(old/name).read_text(),name)
 def test_preexisting_source_scope(self):
  before=json.loads((ROOT/'local/net4e12n-review-v1/before.json').read_text())
  allowed={'CMakeLists.txt','cmake/Web.cmake','scripts/stage-glide3-game-preview.py','experiments/net1/guest.cpp'}
  for name,sha in before.items():
   if name not in allowed:self.assertEqual(hashlib.sha256((ROOT/name).read_bytes()).hexdigest(),sha,name)
 def test_native_contract_and_safe_handoff(self):
  s=(ROOT/'experiments/net4e12n/admission.h').read_text()
  for x in ['site==0x4c594c&&phase==11&&action==3','site==0x4c58cc&&phase==10&&action==2','!menuCount(count)||timeout!=20','pc==0x4a6ab0','g.owner=vm.owner;g.depth=vm.depth;g.contenders=vm.contenders','net4d3::members','a->executionContextHeld(c)','c.terminate','s->frame==c.ebp','net1::barriers::vm::sample(a,c,net4d3::mainEntry)','if(p.mapped)p.status=','if(!s||!s->selected)return net4e12c::pendingAdmission']:
   self.assertIn(x,s)
  self.assertEqual(s.count('net1::barriers::vm::handoffPreservingFrame(a,c,handingOff)'),1)
  self.assertNotIn('barriers::detail::handoff',s)
  self.assertNotRegex(s,r'getMemory<[^;]+?\)\s*=(?!=)')
  for x in ['sleep(','send(','recv(','unlockContext(','lockContext(','wait_for','setTimeout']:self.assertNotIn(x,s)
 def test_bounded_observation(self):
  s=(ROOT/'experiments/net4e12n/observe.h').read_text()
  for x in ['history.size()==128','serial<=48','std::try_to_lock','ACK-published','ACK-consumed','native-continuation']:self.assertIn(x,s)
  self.assertIn('s->reports[peer]++<2',(ROOT/'experiments/net4e12n/admission.h').read_text())
 def test_default_off(self):
  s=(ROOT/'CMakeLists.txt').read_text();self.assertRegex(s,r'option\(NFS_NET4E12N_HOST_MENU[^\n]+OFF\)')
if __name__=='__main__':unittest.main()
