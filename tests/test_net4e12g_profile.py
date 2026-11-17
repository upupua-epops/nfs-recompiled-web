"""Exact HOST1-only retirement alternative and unchanged native execution."""
import hashlib,importlib.util,json,re,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('host1_retirement',ROOT/'scripts/prepare-net4e12g-profile.py');p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)
class Host1Retirement(unittest.TestCase):
 def test_manifest_and_translations(self):
  new=ROOT/'build/net4e12g-host1-profile-v1';info=p.verify(new)
  for name in info['files']:self.assertEqual((new/name).read_bytes(),(ROOT/'build/net4e12e-host9-profile-v2'/name).read_bytes())
 def test_feature_off_restores_existing_policy(self):
  for path,old in [('experiments/net4e8/admission.h','before-admission.h'),('experiments/net4e12c/observe.h','before-observe.h')]:
   s=(ROOT/path).read_text();s=re.sub(r'#ifdef NFS_NET4E12G_HOST1_RETIREMENT\n.*?#endif\n','',s,flags=re.S)
   if path.endswith('observe.h'):s=s.replace(' }\n else o<<"null";',' }else o<<"null";',1)
   self.assertEqual(s,(ROOT/'local/net4e12g-review-v1'/old).read_text())
 def test_unchanged_other_sources(self):
  before=json.loads((ROOT/'local/net4e12g-review-v1/before.json').read_text())
  allowed={'experiments/net4e8/admission.h','experiments/net4e12c/observe.h','CMakeLists.txt','cmake/Web.cmake','scripts/stage-glide3-game-preview.py'}
  for name,h in before.items():
   if name not in allowed:self.assertEqual(hashlib.sha256((ROOT/name).read_bytes()).hexdigest(),h,name)
 def test_native_guards_and_handoff_unchanged(self):
  s=(ROOT/'experiments/net4e8/admission.h').read_text()
  for token in ['g.caller&&g.role&&g.session&&g.membership&&id.count==3','peer.mapped=retirement::address','if(peer.mapped)peer.status=', 'meta.depth==1','meta.waiting!=0','s->ordered&&s->pause&&s->pause==net4e6::pauseEpoch','net1::barriers::detail::handoff(a,c)','net4d3::sameArchitecturalCPU(saved,c)','if(!c.terminate)for','==2)return net4e6::pendingAdmission']:
   self.assertIn(token,s)
  before=(ROOT/'local/net4e12g-review-v1/before-admission.h').read_text()
  self.assertEqual(s[s.index('inline bool admit('):],before[before.index('inline bool admit('):])
 def test_read_only_predicate_and_bounded_actual_credit(self):
  for name in ['experiments/net4e12g/predicate.h','experiments/net4e8/admission.h','experiments/net4e12c/observe.h']:
   s=(ROOT/name).read_text();self.assertNotRegex(s,r'getMemory<[^;]+?\)\s*=(?!=)')
   for forbidden in ['sleep(','recv(','send(','unlockContext(','lockContext(']:self.assertNotIn(forbidden,s)
  s=(ROOT/'experiments/net4e12c/observe.h').read_text()
  self.assertIn('if(result&&!host1CreditSeen',s);self.assertIn('HOST1-retirement-credit-handoff',s);self.assertIn('std::array<Cell,48>',s)
  self.assertIn('else if(s1&&s1->retirementCredit)',s)
if __name__=='__main__':unittest.main()
