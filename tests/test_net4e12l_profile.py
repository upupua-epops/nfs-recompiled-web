"""Exact opt-in Runtime8-only scope, preserved policy and original resources."""
import hashlib,importlib.util,json,re,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('runtime8_retirement',ROOT/'scripts/prepare-net4e12l-profile.py');profile=importlib.util.module_from_spec(spec);spec.loader.exec_module(profile)
class Runtime8(unittest.TestCase):
 def test_profile_and_native_translations(self):
  new=ROOT/'build/net4e12l-runtime8-profile-v1';info=profile.verify(new)
  for name in info['files']:self.assertEqual((new/name).read_bytes(),(ROOT/'build/net4e12j-diagnostic-profile-v6'/name).read_bytes())
 def test_feature_off_exact_baseline(self):
  s=(ROOT/'experiments/net4e2b/admission.h').read_text()
  s=re.sub(r'#ifdef NFS_NET4E12L_RUNTIME8_RETIREMENT\n[^#]*?#else\n([^#]*?)#endif\n',lambda m:m[1],s)
  s=re.sub(r'#ifdef NFS_NET4E12L_RUNTIME8_RETIREMENT\n.*?#endif\n','',s,flags=re.S)
  s=s.replace('const bool report=s->reports[peer]++<2;\n if(report)','const bool report=s->reports[peer]++<2;if(report)')
  self.assertEqual(s,(ROOT/'local/net4e12l-review-v1/before-admission.h').read_text())
 def test_unrelated_sources_intact(self):
  before=json.loads((ROOT/'local/net4e12l-review-v1/before.json').read_text())
  allowed={'experiments/net4e2b/admission.h','CMakeLists.txt','cmake/Web.cmake','scripts/stage-glide3-game-preview.py'}
  for name,sha in before.items():
   if name not in allowed:self.assertEqual(hashlib.sha256((ROOT/name).read_bytes()).hexdigest(),sha,name)
 def test_authentication_and_original_guard_conjunction(self):
  s=(ROOT/'experiments/net4e2b/admission.h').read_text()
  self.assertIn('if(!g.connection&&g.context&&g.caller&&g.role&&g.session&&g.membership&&id.count==3)',s)
  self.assertIn('if(host){g.connection=hostPeer',s)
  for x in ['site==0x4c56c7&&timeout==30&&phase==8&&target!=0','meta.depth==1','meta.waiting!=0','ack!=8','g.order=nativeOrder','g.pending=pending','p.mapped=retirement::address(p.pointer)&&win32::MemMap::containsRange(p.pointer,108)','if(p.mapped)p.status=']:
   self.assertIn(x,s)
  self.assertEqual(s.count('const auto g=guards(a,c,pc);'),1)
  self.assertIn('const auto deny=net4d3::rejection(g);if(deny)',s)
  self.assertIn('net4e12j::rejected(a,c,pc,g,deny);',s)
  self.assertIn('if(!current||uint16_t(a->getMemory<uint16_t>(0x7a2276))==2)return net4d5b::admit',s)
 def test_no_new_handoff_or_native_writes(self):
  s=(ROOT/'experiments/net4e2b/admission.h').read_text()
  self.assertEqual(s.count('net1::barriers::detail::handoff(a,c)'),1)
  addition=s[s.index('s->retirementCredit=false;'):s.index('s->diagnostic.evaluatedArenaLive=live;')]
  self.assertNotRegex(addition,r'getMemory<[^;]+?\)\s*=(?!=)')
  for x in ['send(','recv(','sleep(','unlockContext(','lockContext(','wait_for','ackPublished8[','ackConsumed8[']:self.assertNotIn(x,addition)
  p=(ROOT/'experiments/net4e12l/predicate.h').read_text()
  self.assertIn('i.count!=3',p);self.assertIn('i.current==1?2:1',p)
  self.assertIn('i.arenaLive+1u+1u==i.count',p)
 def test_bounded_existing_diagnostics(self):
  s=(ROOT/'experiments/net4e2b/admission.h').read_text()
  self.assertIn('const bool report=s->reports[peer]++<2;',s)
  self.assertIn('if(report)trace(a,c,s->retirementCredit?',s)
  for name in ['experiments/net4e12j/state.h','experiments/net4e12j/observe.h','experiments/net4e2b/observe.h','experiments/net4e2b/trace.h']:
   before=json.loads((ROOT/'local/net4e12l-review-v1/before.json').read_text());self.assertEqual(hashlib.sha256((ROOT/name).read_bytes()).hexdigest(),before[name])
if __name__=='__main__':unittest.main()
