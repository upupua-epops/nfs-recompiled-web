"""HOST1-only provenance overlay, native instructions and previous policy preservation."""
import importlib.util,re,sys,unittest,json,hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('host1_profile',ROOT/'scripts/prepare-net4e8-profile.py');p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)
class Host1Profile(unittest.TestCase):
 def test_exact_overlay(self):
  for part in [27,30]:
   before=(ROOT/f'build/net4e6-client1-profile-v1/nfs3hp.{part}.cpp').read_text();after=p.adapt(before,part)
   self.assertEqual(re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',before),re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',after))
   restored=after.removeprefix('#include "net4e8/observe.h"\n')
   for pc in p.EXTRA:restored=restored.replace(f'    net4e8::checkpoint(app,cpu,0x{pc:x});\n','')
   restored=restored.replace('net4e8::pendingAdmission(app,cpu,','net4e6::pendingAdmission(app,cpu,').replace('net4e8::checkpoint(app,cpu,','net4e6::checkpoint(app,cpu,').replace('net4e8::Scope net4e8_scope(app,cpu,0x4c58af);','net1::BarrierCallScope net2i_scope(app,cpu,0x4c58af,net1::barriers::CallKind::Continue);')
   self.assertEqual(restored,before);self.assertEqual(after.count('net4e8::Scope'),int(part==30))
   with self.assertRaises(ValueError):p.adapt(after,part)
 def test_manifest(self):self.assertEqual(p.verify(ROOT/'build/net4e8-host1-profile-v2')['net4e8Callsites'],['0x4c58af'])
 def test_native_host1_reset_and_branch(self):
  sys.path.insert(0,str(ROOT/'disasm'));import pefile
  binary=ROOT/'local/web-data-modern/nfs3.exe';pe=pefile.PE(str(binary))
  self.assertEqual(hashlib.sha256(binary.read_bytes()).hexdigest(),'240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
  for pc,hexbytes in [(0x4c5883,'ba09000000b814000000e87e11feff'),(0x4c5892,'31c9ba01000000890d0c015600890dc4367d00'),(0x4c58a5,'e8567ff6ffb814000000e85c11feff'),(0x4c58b4,'b801000000')]:self.assertEqual(pe.get_data(pc-0x400000,len(bytes.fromhex(hexbytes))),bytes.fromhex(hexbytes))
  t=(ROOT/'build/net4e8-host1-profile-v2/nfs3hp.30.cpp').read_text()
  for ns,site in [('net4e4','0x4c588d'),('net4e6','0x4c5a0c'),('net4e2b','0x4c56c7')]:self.assertIn(f'{ns}::Scope {ns}_scope(app,cpu,{site});',t)
  self.assertIn('net1::BarrierCallScope net2i_scope(app,cpu,0x4c59f0,net1::barriers::CallKind::Continue);',t)
 def test_prior_policies_unchanged(self):
  b=json.loads((ROOT/'local/net4e8-review-v1/before.json').read_text())
  for n,h in b.items():
   if n.startswith(('experiments/net4d','experiments/net4e4','experiments/net4e2b','experiments/net4e6','experiments/net1/barrier_admission','include/lib/mutex','src/lib/mutex','src/lib/thread','experiments/modern-glide3')):self.assertEqual(hashlib.sha256((ROOT/n).read_bytes()).hexdigest(),h,n)
 def test_guard_and_trace_contract(self):
  a=(ROOT/'experiments/net4e8/admission.h').read_text();ctx=(ROOT/'experiments/net4e8/context.h').read_text();t=(ROOT/'experiments/net4e8/trace.h').read_text()
  for token in ['site==0x4c58af&&timeout==20&&phase==1','count>2&&count<=8&&host','meta.depth==1','meta.waiting!=0','net1::barriers::detail::handoff(a,c)','sameArchitecturalCPU(saved,c)','==2)return net4e6::pendingAdmission','complete(predecessor.facts)','predecessor={};','!net4e6::current','!net4e4::current','!net4e2b::current','s->pause==net4e6::pauseEpoch','ack!=1']:self.assertIn(token,a)
  for token in ['pc==0x4c588d','pc==0x4c5892','pc==0x4c58a5','pc==0x4c58aa','c.esi==p.identity.count','p.stack-24']:self.assertIn(token,ctx)
  for token in ['serial<=64','events.size()==128','std::try_to_lock','[NET-4E8]']:self.assertIn(token,t)
  for text in [a,ctx,t]:self.assertNotIn('sleep(',text);self.assertNotIn('setTimeout',text)
if __name__=='__main__':unittest.main()
