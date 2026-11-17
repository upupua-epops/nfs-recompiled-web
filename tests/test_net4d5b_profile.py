"""Grouped overlay reversibility, narrow opt-in and genuine native harness outcomes."""
import importlib.util,json,subprocess,sys,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('grouped',ROOT/'scripts/prepare-net4d5b-profile.py');p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)
class Grouped(unittest.TestCase):
 def test_exact_reversible_overlay(self):
  sites=[]
  for part in p.PARTS:
   before=(ROOT/f'build/net4d4b-loading-profile-v1/nfs3hp.{part}.cpp').read_text();after=p.adapt(before,part)
   restored=after.removeprefix('#include "net4d5b/milestones.h"\n')
   for pc in p.SITES.get(part,[]):
    sites.append(pc);old=f'net4d4b::Scope net4d4b_scope(app,cpu,0x{pc:x});' if pc in [0x49bb07,0x49bb83] else f'net1::BarrierCallScope net2i_scope(app,cpu,0x{pc:x});'
    restored=restored.replace(f'net4d5b::Scope net4d5b_scope(app,cpu,0x{pc:x});',old)
   for pc in p.MILESTONES.get(part,[]):restored=restored.replace(f'    net4d5b::milestone(app,cpu,0x{pc:x});\n','')
   restored=restored.replace('net4d5b::admit(app,cpu,','net4d4b::admit(app,cpu,').replace('net4d5b::checkpoint(app,cpu,','net4d4b::checkpoint(app,cpu,')
   self.assertEqual(restored,before)
   with self.assertRaises(ValueError):p.adapt(after,part)
  self.assertEqual(len(set(sites)),10)
 def test_manifest(self):
  self.assertEqual(len(p.verify(ROOT/'build/net4d5b-loading-profile-v2')['net4d5bCallsites']),10)
 def test_explicit_opt_in(self):
  text=(ROOT/'CMakeLists.txt').read_text().split('# options')[0]
  self.assertIn('option(NFS_NET4D5B_LOADING "Experimental grouped ten-callsite Loading admission" OFF)',text)
  with tempfile.TemporaryDirectory(prefix='net4d5b-configure-') as d:
   root=Path(d);(root/'CMakeLists.txt').write_text(text)
   r=subprocess.run(['cmake','-S',d,'-B',str(root/'out'),'-DNFS_NET4D5B_LOADING=ON'],capture_output=True,text=True)
   self.assertNotEqual(r.returncode,0);self.assertIn('NET-4D5B requires',r.stderr)
 def test_72_native_component_cases(self):
  review=ROOT/'local/net4d5b-review-v1';rows=json.loads((review/'matrix.json').read_text())+json.loads((review/'confirmed-client-first-matrix.json').read_text());self.assertEqual(len(rows),72)
  grant_checks=0
  for row in rows:
   self.assertEqual(row['exit'],0,row)
   prefix='confirmed-' if row['order']=='client-first' else ''
   result=json.loads((review/f"{prefix}{row['scenario']}-N{row['N']}-{row['order']}/result.json").read_text());self.assertTrue(result['pass'])
   snapshots=result['loading']['snapshots'];n=row['N']
   for index,s in enumerate(snapshots):
    grant_checks+=s['groupPolicy']['guardChecks']
    for phase in result['loading']['completed']:
     native=s['diagnosis']['phases'][phase];policy=s['groupPolicy']['phases'][phase]
     self.assertEqual([native['calls'],native['returns'],policy['calls'],policy['exits'],policy['returns']],[1]*5)
     if index==0:
      self.assertEqual(native['published'][1:n],[1]*(n-1));self.assertEqual(native['consumed'][1:n],[1]*(n-1))
     else:self.assertEqual([native[k] for k in ['callbacks','requests','replies']],[1]*3)
    for name in ['timeoutBranches','inactivePeerBranches','cancelBranches']:self.assertEqual(s['barriers']['waitOutcomes'][name],0)
    if n==2:self.assertEqual(s['groupPolicy']['hostGrants']+s['groupPolicy']['clientGrants'],0)
   if row['scenario']=='config' and prefix:
    raw=snapshots[0]['diagnosis']['configHexBeforeLocalRestore'];self.assertEqual(len(bytes.fromhex(raw)),2192)
    for s in snapshots[1:]:self.assertEqual(s['diagnosis']['configHexBeforeLocalRestore'],raw)
  self.assertGreater(grant_checks,0)
if __name__=='__main__':unittest.main()
