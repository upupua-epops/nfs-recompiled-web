"""HOST9 scope reversibility, binary evidence and unchanged prior policies."""
import importlib.util,re,sys,unittest,json,hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('host9_profile',ROOT/'scripts/prepare-net4e4-profile.py');p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)
class Host9Profile(unittest.TestCase):
 def test_exact_overlay(self):
  for part in [27,30]:
   before=(ROOT/f'build/net4e2b-runtime8-profile-v5/nfs3hp.{part}.cpp').read_text();after=p.adapt(before,part)
   self.assertEqual(re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',before),re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',after))
   restored=after.removeprefix('#include "net4e4/observe.h"\n').replace('net4e4::pendingAdmission(app,cpu,','net4e2b::admit(app,cpu,').replace('net4e4::checkpoint(app,cpu,','net4e2b::checkpoint(app,cpu,').replace('net4e4::milestone(app,cpu,','net4e2b::milestone(app,cpu,').replace('net4e4::Scope net4e4_scope(app,cpu,0x4c588d);','net1::BarrierCallScope net2i_scope(app,cpu,0x4c588d,net1::barriers::CallKind::Continue);')
   self.assertEqual(restored,before)
   self.assertEqual(after.count('net4e4::Scope'),int(part==30))
   with self.assertRaises(ValueError):p.adapt(after,part)
 def test_manifest(self):self.assertEqual(p.verify(ROOT/'build/net4e4-host9-profile-v2')['net4e4Callsites'],['0x4c588d'])
 def test_original_native_contract(self):
  sys.path.insert(0,str(ROOT/'disasm'));import pefile
  pe=pefile.PE(str(ROOT/'local/web-data-modern/nfs3.exe'))
  self.assertEqual(hashlib.sha256((ROOT/'local/web-data-modern/nfs3.exe').read_bytes()).hexdigest(),'240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
  self.assertEqual(pe.get_data(0x4c5883-0x400000,15),bytes.fromhex('ba09000000b814000000e87e11feff'))
  t=(ROOT/'build/net4e4-host9-profile-v2/nfs3hp.30.cpp').read_text()
  for s in ['0x4c59f0','0x4c58af','0x4c5a0c']:self.assertIn(f'net1::BarrierCallScope net2i_scope(app,cpu,{s},net1::barriers::CallKind::Continue);',t)
  self.assertIn('net4e2b::Scope net4e2b_scope(app,cpu,0x4c56c7);',t)
 def test_prior_sources(self):
  before=json.loads((ROOT/'local/net4e4-review-v1/before.json').read_text())
  for n,h in before.items():
   if n.startswith(('experiments/net4d','experiments/net4e2b','experiments/net1/barrier_admission','include/lib/mutex','src/lib/mutex','src/lib/thread','experiments/modern-glide3')):self.assertEqual(hashlib.sha256((ROOT/n).read_bytes()).hexdigest(),h,n)
 def test_scope_and_bounds(self):
  a=(ROOT/'experiments/net4e4/admission.h').read_text();t=(ROOT/'experiments/net4e4/trace.h').read_text();o=(ROOT/'experiments/net4e4/observe.h').read_text()
  for token in ['site==0x4c588d&&timeout==20&&phase==9','count>2&&count<=8&&host','meta.depth==1','meta.waiting!=0','net1::barriers::detail::handoff(a,c)','sameArchitecturalCPU(saved,c)','==2)return net4e2b::admit','!net4e2b::current']:self.assertIn(token,a)
  for token in ['serial<=96','events.size()==192','std::try_to_lock']:self.assertIn(token,t)
  self.assertIn('if(watched&&firstWaitFrame!=c.ebp)',o)
  for s in [a,t,o]:self.assertNotIn('sleep(',s);self.assertNotIn('setTimeout',s)
if __name__=='__main__':unittest.main()
