"""NET-2J component coverage: runtime8, not physical Escape or a pause menu."""
from pathlib import Path
import hashlib,json,struct,sys,unittest
ROOT=Path(__file__).resolve().parents[1]
FIXTURE=ROOT/'build/net2j-runtime-fixture-v1'
RESULTS=ROOT/'local/net2j-paired-final-v1/results.json'
class RuntimeBarrierFixture(unittest.TestCase):
 @classmethod
 def setUpClass(cls):
  cls.meta=json.loads((FIXTURE/'evidence.json').read_text());cls.header=(FIXTURE/'net2h_fixture.h').read_text()
 def test_pinned_and_unchanged_native_input(self):
  self.assertEqual(self.meta['binary']['sha256'],'240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
  for key,name in [('generatedHeader','net2h_fixture.h'),('mappedImage','guest-image.bin')]:
   b=(FIXTURE/name).read_bytes();self.assertEqual(self.meta[key],dict(size=len(b),sha256=hashlib.sha256(b).hexdigest()))
  image=(FIXTURE/'guest-image.bin').read_bytes();offset=0x4c56c7-0x400000
  self.assertEqual(image[offset],0xe8)
  self.assertEqual(0x4c56cc+struct.unpack_from('<i',image,offset+1)[0],0x4a6a10)
 def test_runtime_call_only_and_honest_scope(self):
  self.assertEqual(self.meta['runtimeBarrierPhase'],8);self.assertFalse(self.meta['commonAdmission'])
  self.assertIn('not an Escape/UI/race replay',self.meta['scope'])
  self.assertEqual(len(self.meta['calls']),2)
  for row in self.meta['calls']:
   self.assertEqual(row['phase'],8);self.assertEqual(row['caller'],'0x4c55a0');self.assertEqual(row['callsite'],'0x4c56c7')
  for instruction in ['004c56a9','004c56ae','004c56c7','004a6ab0','004a6b87','004a6c33','004a6c8b','004a6ccd']:
   self.assertIn('// '+instruction+' ',self.header)
  self.assertNotIn('net1::barrierAdmission(',self.header)
  self.assertNotIn('unsupportedInstruction(',self.header)
 def test_original_round_trip_and_controlled_retention(self):
  rows=json.loads(RESULTS.read_text());self.assertEqual(len(rows),40)
  self.assertEqual(sum(p['scenario']=='retention8' for p in rows),20)
  for pair in rows:
   for role,result in pair['roles'].items():
    self.assertEqual(result['code'],0)
    self.assertEqual([r['phase'] for r in result['records'] if r['event']=='NET2H-COMPLETE'],[8])
    t=next(r for r in result['records'] if r['event']=='NET2H-TRANSPORT')
    self.assertEqual((t['tx'],t['rx'],t['consumed'],t['queued']),(6,6,6,0))
    if pair['scenario']=='retention8':
     b=next(r for r in result['records'] if r['event']=='NET2H-BLOCKED')
     self.assertEqual((b['phase'],b['queued'],b['consumed'],b['depth']),(8,6,0,1));self.assertGreaterEqual(b['pendingWithBytes'],512)
    callbackPC='0x4a6c8b' if role=='host' else '0x4a6ccd'
    self.assertEqual([r['phase'] for r in result['records'] if r.get('pc')==callbackPC],[8])
 def test_production_still_restricts_exact_startup_sites(self):
  import importlib.util
  path=ROOT/'scripts/net2i_profile.py';spec=importlib.util.spec_from_file_location('net2i',path)
  mod=importlib.util.module_from_spec(spec);spec.loader.exec_module(mod)
  sites=[pc for row in mod.SITES.values() for pc in row]
  self.assertEqual(len(sites),12);self.assertNotIn(0x4c56c7,sites)

if __name__=='__main__':unittest.main()
