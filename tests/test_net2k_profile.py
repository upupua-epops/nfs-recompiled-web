"""NET-2K reproducible exact runtime8 extension; no game/browser execution."""
from pathlib import Path
import importlib.util,json,re,sys,unittest,hashlib,subprocess
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
from net2i_profile import SITES,scope_calls
GAME=ROOT/'build/modern-glide3-game-generation-1080-v1'
PROFILE=ROOT/'build/net2k-runtime8-profile-v1'
FIXTURE=ROOT/'build/net2k-runtime-fixture-v1'
class Runtime8Profile(unittest.TestCase):
 def test_whole_native_functions_and_instruction_bytes(self):
  meta=json.loads((FIXTURE/'evidence.json').read_text());text=(FIXTURE/'net2h_fixture.h').read_text()
  self.assertEqual(len(meta['functions']),28)
  image=(FIXTURE/'guest-image.bin').read_bytes()
  for pc,raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[+-]',text):
   b=bytes.fromhex(raw);offset=int(pc,16)-0x400000;self.assertEqual(image[offset:offset+len(b)],b)
  for pc in ['004a6ab0','004a6b87','004a6c33','004a6c8b','004a6ccd']:
   self.assertIn('// '+pc+' ',text)
  self.assertNotIn('unsupportedInstruction(',text)
 def test_real_production_pairs_and_original_publications(self):
  result=ROOT/'local/net2k-paired-final-v3'
  pairs=json.loads((result/'results.json').read_text());self.assertEqual(len(pairs),40)
  for pair in pairs:
   for role,data in pair['roles'].items():
    records=data['records'];self.assertEqual(data['code'],0)
    complete=[e['phase'] for e in records if e['event']=='NET2H-COMPLETE'];self.assertEqual(complete,[8])
    passed=next(e for e in records if e['event']=='NET2H-PASS');self.assertGreater(passed['pairHandoffs'],0)
    transport=next(e for e in records if e['event']=='NET2H-TRANSPORT')
    self.assertEqual((transport['tx'],transport['rx'],transport['consumed'],transport['queued']),(6,6,6,0))
    name=f"{pair['scenario']}-{pair['iteration']}-{role}.log"
    line=next(s for s in (result/name).read_text().splitlines() if s.startswith('NET2I-POLICY '))
    r=json.loads(line.split(' ',1)[1])['runtime8']
    self.assertEqual(r['callbacks'],1);self.assertEqual(r['handoffs'],passed['handoffs'])
    self.assertEqual(r['lastTarget'],2591)
    self.assertEqual((r['ackPublished'],r['ackConsumed']),(1,1) if role=='host' else (0,0))
    self.assertEqual((r['requestPublished'],r['requestConsumed']),(1,1) if role=='client' else (0,0))
 def test_default_startup_is_still_exactly_twelve(self):
  text='\n'.join(scope_calls((GAME/f'nfs3hp.{part}.cpp').read_text(),part) for part in SITES)
  self.assertEqual(text.count('BarrierCallScope net2i_scope'),12)
  self.assertNotIn('CallKind::Runtime8',text)
 def test_one_extra_scope_no_native_instruction_change(self):
  sites=[]
  for part in SITES:
   original=(GAME/f'nfs3hp.{part}.cpp').read_text();adapted=scope_calls(original,part,True)
   sites+=re.findall(r'BarrierCallScope net2i_scope\(app,cpu,(0x[0-9a-f]+)',adapted)
   stripped=re.sub(r'^    (?:\{ // NET-2I audited callsite[^\n]*|net1::BarrierCallScope[^\n]*|} // NET-2I audited callsite|net1::postRuntime8Checkpoint[^\n]*)\n','',adapted,flags=re.M)
   self.assertEqual(stripped.removeprefix('#include "guest.h"\n'),original)
   self.assertEqual(adapted.count('CallKind::Runtime8'),1 if part==30 else 0)
   with self.assertRaises(ValueError):scope_calls(adapted,part,True)
  self.assertEqual(len(sites),13);self.assertEqual(sites.count('0x4c56c7'),1)
 def test_manifest_and_compiled_input_are_explicit(self):
  meta=json.loads((PROFILE/'evidence.json').read_text())
  self.assertTrue(meta['runtime8Admission']);self.assertEqual(meta['runtime8Arguments'],[30,8])
  self.assertEqual(len(meta['barrierCallsites']),12)
  text='\n'.join(p.read_text() for p in PROFILE.glob('*.cpp'))
  self.assertEqual(text.count('BarrierCallScope net2i_scope'),13)
  self.assertEqual(text.count('barrierAdmission('),2)
  self.assertEqual(text.count('postRuntime8Checkpoint('),4)
  self.assertNotRegex(text,r'net1::(?:phase1Admission|hostAck15Admission)\(')
  f=json.loads((FIXTURE/'evidence.json').read_text())
  self.assertTrue(f['commonAdmission'] and f['runtime8Admission']);self.assertEqual(f['runtimeTarget'],2591)
  for row in f['calls']:self.assertEqual((row['phase'],row['loopIndex'],row['callsite']),(8,2591,'0x4c56c7'))
  data=(FIXTURE/'net2h_fixture.h').read_bytes();self.assertEqual(hashlib.sha256(data).hexdigest(),f['generatedHeader']['sha256'])
  self.assertEqual(data.count(b'CallKind::Runtime8'),2)
 def test_runtime_flag_requires_common_policy(self):
  result=subprocess.run([sys.executable,'-B',str(ROOT/'scripts/prepare-net1-address-profile.py'),'--runtime8-admission'],capture_output=True,text=True)
  self.assertNotEqual(result.returncode,0);self.assertIn('requires --common-barrier-admission',result.stderr)

if __name__=='__main__':unittest.main()
