"""Runtime8 overlay reversibility and independent admission/observer boundaries."""
import importlib.util,re,sys,unittest,json,hashlib
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('runtime8_profile',ROOT/'scripts/prepare-net4e2b-profile.py');p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)
class Runtime8Profile(unittest.TestCase):
 def test_exact_reversible_overlay(self):
  for part in [27,30]:
   before=(ROOT/f'build/net4d5b-loading-profile-v2/nfs3hp.{part}.cpp').read_text();after=p.adapt(before,part)
   self.assertEqual(re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',before),re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',after))
   restored=after.removeprefix('#include "net4e2b/observe.h"\n')
   for pc in p.EXTRA.get(part,[]):restored=restored.replace(f'    net4e2b::checkpoint(app,cpu,0x{pc:x});\n','')
   restored=restored.replace('net4e2b::admit(app,cpu,','net4d5b::admit(app,cpu,').replace('net4e2b::checkpoint(app,cpu,','net4d5b::checkpoint(app,cpu,')
   restored=restored.replace('net4e2b::Scope net4e2b_scope(app,cpu,0x4c56c7);','net1::BarrierCallScope net2i_scope(app,cpu,0x4c56c7,net1::barriers::CallKind::Runtime8);').replace('net4e2b::milestone(app,cpu,0x4c48d0);','net4d5b::milestone(app,cpu,0x4c48d0);')
   self.assertEqual(restored,before)
   with self.assertRaises(ValueError):p.adapt(after,part)
 def test_verified_manifest(self):
  self.assertEqual(p.verify(ROOT/'build/net4e2b-runtime8-profile-v5')['net4e2bCallsites'],['0x4c56c7'])
 def test_previous_policies_unchanged(self):
  before=json.loads((ROOT/'local/net4e2b-review-v1/before.json').read_text())
  for n,h in before.items():
   if n.startswith(('experiments/net4d','experiments/net1/barrier_admission','scripts/prepare-net4d','include/lib/mutex','src/lib/mutex','src/lib/thread','experiments/modern-glide3')):self.assertEqual(hashlib.sha256((ROOT/n).read_bytes()).hexdigest(),h,n)
 def test_temporal_trace_bounds_and_n2_delegation(self):
  trace=(ROOT/'experiments/net4e2b/trace.h').read_text();policy=(ROOT/'experiments/net4e2b/admission.h').read_text();observer=(ROOT/'experiments/net4e2b/observe.h').read_text()
  self.assertIn('events.size()==192',trace);self.assertIn('serial<=96',trace);self.assertIn('std::try_to_lock',trace)
  self.assertNotIn('std::mutex traceMutex',trace);self.assertIn('net4d5b::publication',trace)
  self.assertIn('==2)return net4d5b::admit',policy);self.assertIn('if(count<=2||count>8)return;',observer)
  self.assertIn('net1::barriers::detail::handoff(a,c)',policy);self.assertIn('sameArchitecturalCPU(saved,c)',policy)
  for text in [trace,policy,observer]:self.assertNotIn('sleep(',text);self.assertNotIn('setTimeout',text)
if __name__=='__main__':unittest.main()
