"""CLIENT1-only reversible overlay and original code/provenance boundaries."""
import importlib.util,re,sys,unittest,json,hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('client1_profile',ROOT/'scripts/prepare-net4e6-profile.py');p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)
class Client1Profile(unittest.TestCase):
 def test_exact_overlay(self):
  for part in [27,30]:
   before=(ROOT/f'build/net4e4-host9-profile-v2/nfs3hp.{part}.cpp').read_text();after=p.adapt(before,part)
   self.assertEqual(re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',before),re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',after))
   restored=after.removeprefix('#include "net4e6/observe.h"\n')
   for pc in p.EXTRA:restored=restored.replace(f'    net4e6::checkpoint(app,cpu,0x{pc:x});\n','')
   restored=restored.replace('net4e6::pendingAdmission(app,cpu,','net4e4::pendingAdmission(app,cpu,').replace('net4e6::checkpoint(app,cpu,','net4e4::checkpoint(app,cpu,').replace('net4e6::Scope net4e6_scope(app,cpu,0x4c5a0c);','net1::BarrierCallScope net2i_scope(app,cpu,0x4c5a0c,net1::barriers::CallKind::Continue);')
   self.assertEqual(restored,before);self.assertEqual(after.count('net4e6::Scope'),int(part==30))
   with self.assertRaises(ValueError):p.adapt(after,part)
 def test_manifest(self):self.assertEqual(p.verify(ROOT/'build/net4e6-client1-profile-v1')['net4e6Callsites'],['0x4c5a0c'])
 def test_native_call_and_reset(self):
  sys.path.insert(0,str(ROOT/'disasm'));import pefile
  binary=ROOT/'local/web-data-modern/nfs3.exe';pe=pefile.PE(str(binary))
  self.assertEqual(hashlib.sha256(binary.read_bytes()).hexdigest(),'240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
  self.assertEqual(pe.get_data(0x4c5a07-0x400000,10),bytes.fromhex('b814000000e8ff0ffeff'))
  self.assertEqual(pe.get_data(0x4c5a02-0x400000,5),bytes.fromhex('e8f97df6ff'))
  t=(ROOT/'build/net4e6-client1-profile-v1/nfs3hp.30.cpp').read_text()
  for site in ['0x4c59f0','0x4c58af']:self.assertIn(f'net1::BarrierCallScope net2i_scope(app,cpu,{site},net1::barriers::CallKind::Continue);',t)
  self.assertIn('net4e4::Scope net4e4_scope(app,cpu,0x4c588d);',t);self.assertIn('net4e2b::Scope net4e2b_scope(app,cpu,0x4c56c7);',t)
 def test_prior_policies_unchanged(self):
  b=json.loads((ROOT/'local/net4e6-review-v1/before.json').read_text())
  for n,h in b.items():
   if n.startswith(('experiments/net4d','experiments/net4e4','experiments/net4e2b','experiments/net1/barrier_admission','include/lib/mutex','src/lib/mutex','src/lib/thread','experiments/modern-glide3')):self.assertEqual(hashlib.sha256((ROOT/n).read_bytes()).hexdigest(),h,n)
 def test_guard_and_trace_contract(self):
  a=(ROOT/'experiments/net4e6/admission.h').read_text();ctx=(ROOT/'experiments/net4e6/context.h').read_text();t=(ROOT/'experiments/net4e6/trace.h').read_text()
  for token in ['site==0x4c5a0c&&timeout==20&&phase==1','count>2&&count<=8&&!host']:self.assertIn(token,ctx)
  for token in ['meta.depth==1','meta.waiting!=0','!g.context','net1::barriers::detail::handoff(a,c)','sameArchitecturalCPU(saved,c)','==2)return net4e4::pendingAdmission','complete(predecessor.facts)','predecessor={};','!net4e4::current','!net4e2b::current']:self.assertIn(token,a)
  for token in ['serial<=64','events.size()==128','std::try_to_lock']:self.assertIn(token,t)
  for text in [a,ctx,t]:self.assertNotIn('sleep(',text);self.assertNotIn('setTimeout',text)
if __name__=='__main__':unittest.main()
