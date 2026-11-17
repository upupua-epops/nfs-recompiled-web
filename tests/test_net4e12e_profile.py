"""Exact authorized HOST9 delta; unchanged callers and all other admissions."""
import hashlib,importlib.util,json,re,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('retirement_profile',ROOT/'scripts/prepare-net4e12e-profile.py');p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)
class Retirement(unittest.TestCase):
 def test_manifest_and_native_translations(self):
  new=ROOT/'build/net4e12e-host9-profile-v2';p.verify(new)
  for part in [27,30]:self.assertEqual((new/f'nfs3hp.{part}.cpp').read_bytes(),(ROOT/f'build/net4e12c-diagnostic-profile-v2/nfs3hp.{part}.cpp').read_bytes())
 def test_exact_off_policy(self):
  text=(ROOT/'experiments/net4e4/admission.h').read_text()
  restored=re.sub(r'#ifdef NFS_NET4E12E_HOST9_RETIREMENT\n.*?#endif\n','',text,flags=re.S)
  self.assertEqual(restored,(ROOT/'local/net4e12e-review-v1/before-admission.h').read_text())
  for token in ['g.caller&&g.role&&g.session&&g.membership&&id.count==3','peer.mapped=retirement::address','if(peer.mapped)peer.status=','meta.depth==1','meta.waiting!=0','net1::barriers::detail::handoff(a,c)']:self.assertIn(token,text)
 def test_other_policies_unchanged(self):
  before=json.loads((ROOT/'local/net4e12e-review-v1/before.json').read_text())
  for name,h in before.items():
   if name.startswith(('experiments/net4','experiments/net1','experiments/modern-glide3','src/lib/mutex','src/lib/thread')) and name not in ['experiments/net4e4/admission.h','experiments/net4e12c/observe.h']:
    self.assertEqual(hashlib.sha256((ROOT/name).read_bytes()).hexdigest(),h,name)
 def test_no_new_native_writes_or_protocol(self):
  for name in ['experiments/net4e12e/predicate.h','experiments/net4e12c/observe.h','experiments/net4e4/admission.h']:
   s=(ROOT/name).read_text();self.assertNotRegex(s,r'getMemory<[^;]+?\)\s*=(?!=)')
   for forbidden in ['sleep(','recv(','send(','unlockContext(','lockContext(']:self.assertNotIn(forbidden,s)
  s=(ROOT/'experiments/net4e12c/observe.h').read_text();self.assertIn('if(result&&!creditSeen',s);self.assertIn('HOST9-retirement-credit-handoff',s)
if __name__=='__main__':unittest.main()
