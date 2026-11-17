"""Passive Runtime8 capture: exact feature-off restoration and policy isolation."""
import hashlib,importlib.util,json,re,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('runtime8_diagnostic_profile',ROOT/'scripts/prepare-net4e12j-profile.py');profile=importlib.util.module_from_spec(spec);spec.loader.exec_module(profile)
class Diagnostics(unittest.TestCase):
 def test_manifest_and_original_translations(self):
  new=ROOT/'build/net4e12j-diagnostic-profile-v6';info=profile.verify(new)
  for name in info['files']:self.assertEqual((new/name).read_bytes(),(ROOT/'build/net4e12g-host1-profile-v1'/name).read_bytes())
 def test_feature_off_restores_original_policy(self):
  pairs=[('experiments/net4e2b/admission.h','before-admission.h'),('experiments/net4e12c/observe.h','before-observe.h')]
  for name,old in pairs:
   s=(ROOT/name).read_text();s=re.sub(r'#ifdef NFS_NET4E12J_DIAGNOSTICS\n.*?#endif\n','',s,flags=re.S)
   s=s.replace(');\n win32::Mutex::AdmissionSnapshot',');win32::Mutex::AdmissionSnapshot')
   s=s.replace('trace(a,c,net4d3::names[deny],pc);}\n return false;}','trace(a,c,net4d3::names[deny],pc);}return false;}')
   s=s.replace('o<<"]}}";value.pop_back();value+=o.str();\n return value.c_str();','o<<"]}}";value.pop_back();value+=o.str();return value.c_str();')
   self.assertEqual(s,(ROOT/'local/net4e12j-review-v1'/old).read_text())
 def test_other_sources_unchanged(self):
  before=json.loads((ROOT/'local/net4e12j-review-v1/before.json').read_text())
  allowed={'experiments/net4e2b/admission.h','experiments/net4e12c/observe.h','CMakeLists.txt','cmake/Web.cmake','scripts/stage-glide3-game-preview.py'}
  for name,sha in before.items():
   if name not in allowed:self.assertEqual(hashlib.sha256((ROOT/name).read_bytes()).hexdigest(),sha,name)
 def test_single_evaluation_and_actual_original_count(self):
  s=(ROOT/'experiments/net4e2b/admission.h').read_text()
  self.assertEqual(s.count('const auto g=guards(a,c,pc);'),1)
  self.assertIn('s->diagnostic.evaluatedArenaLive=live;',s)
  self.assertIn('net4e12j::rejected(a,c,pc,g,deny);',s)
  self.assertIn('meta.depth==1',s);self.assertIn('meta.waiting!=0',s)
 def test_no_native_writes_transport_or_waits(self):
  for name in ['experiments/net4e12j/state.h','experiments/net4e12j/observe.h']:
   s=(ROOT/name).read_text();self.assertNotRegex(s,r'getMemory<[^;]+?\)\s*=(?!=)')
   for forbidden in ['sleep(','recv(','send(','unlockContext(','lockContext(','handoff(','lock_guard','unique_lock','wait_for','syncfs']:self.assertNotIn(forbidden,s)
  s=(ROOT/'experiments/net4e12j/observe.h').read_text();self.assertIn('tryAdmissionSnapshot',s);self.assertIn('transportReceipt\\":null',s)
  self.assertIn('nativeMembershipGeneration\\":null',s);self.assertNotIn('containsRange(',s);self.assertNotIn('executionContextHeld(',s)
 def test_pinned_mapping_lifetime(self):
  s=(ROOT/'build/glide3-graphics-defaults-profile-v1/nfs3hp.cpp').read_text()
  self.assertIn('{ s__dataSegment, 0x536000, 226816 }',s)
  self.assertIn('{ nullptr, 0x56e000, 4919296 }',s)
  self.assertEqual(0x536000+226816,0x56d600);self.assertEqual(0x56e000+4919296,0xa1f000)
  m=(ROOT/'src/lib/memmap.cpp').read_text();self.assertIn('s_sections = sections;',m)
  self.assertIn('s_sections.clear();',m)
 def test_bounded_host_rejection_only(self):
  s=(ROOT/'experiments/net4e12j/observe.h').read_text()
  self.assertIn('!s->valid||!s->host||pc!=0x4a6ab0||deny!=6',s)
  self.assertIn('if(captureAttempts==32)return;',s);self.assertIn('net4e12c::publish(o.str())',s);self.assertNotIn('std::atomic',s);self.assertNotIn('std::mutex',s)
if __name__=='__main__':unittest.main()
