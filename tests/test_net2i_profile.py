"""NET-2I exact, reversible scopes; no runtime or browser side effects."""
from pathlib import Path
import re
import sys
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'scripts'))
from net2i_profile import SITES,scope_calls,pending_hooks
ROOT=Path(__file__).resolve().parents[1]
GAME=ROOT/'build/modern-glide3-game-generation-1080-v1'

class CommonProfile(unittest.TestCase):
 def test_exact_sites_and_unchanged_instructions(self):
  found=[]
  for part,sites in SITES.items():
   original=(GAME/f'nfs3hp.{part}.cpp').read_text();adapted=scope_calls(original,part)
   found+=re.findall(r'BarrierCallScope net2i_scope\(app,cpu,(0x[0-9a-f]+)\)',adapted)
   stripped=re.sub(r'^    (?:\{ // NET-2I audited callsite[^\n]*|net1::BarrierCallScope[^\n]*|} // NET-2I audited callsite)\n','',adapted,flags=re.M)
   self.assertEqual(stripped.removeprefix('#include "guest.h"\n'),original)
   with self.assertRaises(ValueError):scope_calls(adapted,part)
   first=f'{sites[0]:08x}'
   with self.assertRaises(ValueError):scope_calls(original.replace('// '+first,'// 00000000',1),part)
  self.assertEqual(len(found),12);self.assertEqual(len(set(found)),12)
 def test_only_two_pending_hooks_and_no_legacy_stacking(self):
  original=(GAME/'nfs3hp.27.cpp').read_text();adapted=pending_hooks(original)
  self.assertEqual(re.findall(r'barrierAdmission\(app,cpu,(0x[0-9a-f]+)\)',adapted),['0x4a6ab0','0x4a6b87'])
  self.assertEqual(re.sub(r'^    net1::barrier(?:Admission|Checkpoint)[^\n]*\n','',adapted,flags=re.M).removeprefix('#include "guest.h"\n'),original)
  for legacy in ['phase1Admission','hostAck15Admission']:
   with self.assertRaises(ValueError):pending_hooks(original+'net1::'+legacy+'(')
 def test_scopes_authenticate_cpu_frame_not_return_address(self):
  header=(ROOT/'experiments/net1/barrier_admission.h').read_text()
  for guard in ['s->context!=&cpu','s->frame!=cpu.ebp','s->owner!=SDL_GetCurrentThreadID()','s->fs!=cpu.efs','current=previous']:
   self.assertIn(guard,header)
  self.assertNotIn('cpu.ebp+20',header)
  self.assertNotRegex(header,r'getMemory<[^>]+>\([^\n]+\)\s*=(?!=)')
 def test_generated_profile_has_no_overlapping_policies(self):
  profile=ROOT/'build/net2i-common-barrier-profile-v3'
  text='\n'.join(p.read_text() for p in profile.glob('*.cpp'))
  self.assertEqual(text.count('net1::BarrierCallScope net2i_scope('),12)
  self.assertEqual(text.count('net1::barrierAdmission('),2)
  self.assertNotRegex(text,r'net1::(?:phase1Admission|hostAck15Admission)\(')

if __name__=='__main__':unittest.main()
