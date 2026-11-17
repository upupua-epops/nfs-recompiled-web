"""Passive wrapper isolation and unchanged original admission sources."""
import importlib.util,json,re,hashlib,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('diagnostics_profile',ROOT/'scripts/prepare-net4e12c-profile.py');p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)
class Diagnostics(unittest.TestCase):
 def test_reversible(self):
  for part in [27,30]:
   before=(ROOT/f'build/net4e13b-host11-profile-v2/nfs3hp.{part}.cpp').read_text();after=p.adapt(before,part)
   restored=after.removeprefix(p.PREFIX).replace(p.HOOK,'').replace('net4e12c::checkpoint(app,cpu,','net4e13b::checkpoint(app,cpu,').replace('net4e12c::pendingAdmission(app,cpu,','net4e13b::pendingAdmission(app,cpu,')
   self.assertEqual(before,restored)
   self.assertEqual(re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',before),re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',after))
   with self.assertRaises(ValueError):p.adapt(after,part)
 def test_previous_policies_exact(self):
  before=json.loads((ROOT/'local/net4e12c-review-v1/before.json').read_text())
  for path,h in before.items():
   if path.startswith(('experiments/net4','experiments/net1/barrier_admission','src/lib/mutex','src/lib/thread','experiments/modern-glide3')):
    self.assertEqual(hashlib.sha256((ROOT/path).read_bytes()).hexdigest(),h,path)
 def test_pass_through_and_bounded(self):
  s=(ROOT/'experiments/net4e12c/observe.h').read_text()
  body=s[s.index('inline bool pendingAdmission'):s.index('inline void checkpoint')]
  self.assertEqual(body.count('net4e13b::pendingAdmission(a,c,pc)'),1);self.assertEqual(body.count('return result;'),1)
  self.assertIn('rejected[6].load()!=before',body)
  self.assertIn('!first9',body);self.assertIn('following<4',s);self.assertIn('array<Cell,48>',s)
  self.assertNotRegex(s,r'getMemory<[^;]+?\)\s*=(?!=)')
  for forbidden in ['lock_guard','unique_lock','sleep(','recv(','send(','getResource(']:self.assertNotIn(forbidden,s)
  self.assertIn('memory_order_release',s);self.assertIn('memory_order_acquire',s)
 def test_manifest(self):p.verify(ROOT/'build/net4e12c-diagnostic-profile-v2')
if __name__=='__main__':unittest.main()
