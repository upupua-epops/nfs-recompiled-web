"""Loading15/16 overlay, isolation and native instruction preservation."""
import importlib.util
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('loading',ROOT/'scripts/prepare-net4d4b-profile.py');profile=importlib.util.module_from_spec(spec);spec.loader.exec_module(profile)
class Loading(unittest.TestCase):
 def configure(self,flags):
  with tempfile.TemporaryDirectory(prefix='net4d4b-cmake-') as d:
   p=Path(d);(p/'CMakeLists.txt').write_text((ROOT/'CMakeLists.txt').read_text().split('# options')[0])
   return subprocess.run(['cmake','-S',str(p),'-B',str(p/'out'),*flags],capture_output=True,text=True)
 def test_default_and_reject_unisolated(self):
  self.assertEqual(self.configure([]).returncode,0)
  self.assertIn('option(NFS_NET4D4B_LOADING "Experimental Loading15/16 admission only" OFF)',(ROOT/'CMakeLists.txt').read_text())
  r=self.configure(['-DNFS_NET4D4B_LOADING=ON']);self.assertNotEqual(r.returncode,0);self.assertIn('NET-4D4B requires',r.stderr)
 def test_exact_overlay_reversible(self):
  for part in [25,27]:
   before=(ROOT/f'build/net4d3-readiness-profile-v6/nfs3hp.{part}.cpp').read_text()
   after=profile.adapt(before,part);restored=after.removeprefix('#include "net4d4b/admission.h"\n')
   if part==25:
    for pc in [0x49bb07,0x49bb83]:restored=restored.replace(f'net4d4b::Scope net4d4b_scope(app,cpu,0x{pc:x});',f'net1::BarrierCallScope net2i_scope(app,cpu,0x{pc:x});')
   else:restored=restored.replace('net4d4b::admit(app,cpu,','net4d3::admit(app,cpu,').replace('net4d4b::checkpoint(app,cpu,','net4d3::checkpoint(app,cpu,')
   self.assertEqual(before,restored)
   with self.assertRaises(ValueError):profile.adapt(after,part)
 def test_manifest_verified(self):
  x=profile.verify(ROOT/'build/net4d4b-loading-profile-v1');self.assertEqual(x['net4d4bPhases'],[15,16])
 def test_matrix(self):
  for order in ['request-first','simultaneous']:
   for n in [2,3,4,8]:
    r=json.loads((ROOT/f'local/net4d4b-review-v1/final-{order}-N{n}/result.json').read_text());self.assertTrue(r['pass'])
    for s in r['loading']['snapshots']:
     for p in s['loadingPolicy']['phases']:
      self.assertEqual([p['calls'],p['exits'],p['returns']],[1,1,1])
      self.assertTrue(all(v==1 for v in p['ackPublished'][1:n]) if s is r['loading']['snapshots'][0] else p['clientReplies']==1)
if __name__=='__main__':unittest.main()
