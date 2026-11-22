import hashlib,json,re,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
class Profile(unittest.TestCase):
 def test_original_translation(self):
  old=ROOT/'build/net4e12p-passive-profile-v9';new=ROOT/'build/net4e12r-finish-profile-v3'
  for p in new.glob('nfs3hp.*.cpp'):
   s=p.read_text()
   if p.name in ['nfs3hp.27.cpp','nfs3hp.30.cpp','nfs3hp.42.cpp']:
    s=s.removeprefix('#include "net4e12r/observe.h"\n').replace('net4e12r::pendingAdmission(app,cpu,','net4e12n::pendingAdmission(app,cpu,').replace('net4e12r::checkpoint(app,cpu,','net4e12p::priorCheckpoint(app,cpu,').replace('net4e12r::Scope net2i_scope(app,cpu,0x4c556e);','net1::BarrierCallScope net2i_scope(app,cpu,0x4c556e,net1::barriers::CallKind::Finish);')
   self.assertEqual(s,(old/p.name).read_text(),p.name)
 def test_other_admissions_untouched(self):
  before=json.loads((ROOT/'local/net4e12r-review-v1/before.json').read_text())
  for name,h in before.items():
   if name.startswith('experiments/') and (name.endswith('admission.h') or name.endswith('predicate.h')):self.assertEqual(hashlib.sha256((ROOT/name).read_bytes()).hexdigest(),h,name)
 def test_exact_call_and_guards(self):
  s=(ROOT/'experiments/net4e12r/admission.h').read_text()
  self.assertIn('site==0x4c556e&&timeout==120&&phase==7&&finishCount(count)',s)
  for t in ['net4d3::members','!s->outerStable','!net4e13b::current','finishHostConnections(in)','net1::barriers::vm::sample(a,c,net4d3::mainEntry)','net1::barriers::vm::handoffPreservingFrame(a,c,handingOff)']:self.assertIn(t,s)
  self.assertNotRegex(s,r'getMemory<[^\n]+>\([^\n]+\)\s*=(?!=)')
 def test_opt_in_and_export(self):
  s=(ROOT/'CMakeLists.txt').read_text();self.assertRegex(s,r'option\(NFS_NET4E12R_FINISH7[^\n]+ OFF\)')
  self.assertIn('net4e12r::diagnosticSnapshot()', (ROOT/'experiments/net1/guest.cpp').read_text())
 def test_original_teardown_fixture(self):
  s=(ROOT/'build/net4e12r-component-fixture-v1/net2h_fixture.h').read_text()
  self.assertEqual(s.count('inline void Methods::sub_4c5560('),1)
  self.assertIn('004c556e  e89d14feff',s);self.assertIn('004c5580  e8db5d0200',s)
  self.assertIn('net4e12r::Scope net2i_scope(app,cpu,0x4c556e);',s)
if __name__=='__main__':unittest.main()
