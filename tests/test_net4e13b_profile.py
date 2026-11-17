"""Exact native HOST action3 scope; unchanged native instructions and old policies."""
import hashlib, importlib.util, json, re, sys, unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('host11_profile',ROOT/'scripts/prepare-net4e13b-profile.py');p=importlib.util.module_from_spec(spec);spec.loader.exec_module(p)
class Host11Profile(unittest.TestCase):
 def test_reversible_overlay(self):
  for part in [27,30]:
   before=(ROOT/f'build/net4e8-host1-profile-v2/nfs3hp.{part}.cpp').read_text();after=p.adapt(before,part)
   self.assertEqual(re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',before),re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[-+]',after))
   restored=after.removeprefix(p.PREFIX).replace('    net4e13b::checkpoint(app,cpu,0x4c5951);\n','').replace(p.WRAPPED,p.CALL).replace('net4e13b::checkpoint(app,cpu,','net4e8::checkpoint(app,cpu,').replace('net4e13b::pendingAdmission(app,cpu,','net4e8::pendingAdmission(app,cpu,')
   self.assertEqual(restored,before);self.assertEqual(after.count('net4e13b::Scope'),int(part==30))
   with self.assertRaises(ValueError):p.adapt(after,part)
 def test_manifest(self):self.assertEqual(p.verify(ROOT/'build/net4e13b-host11-profile-v2')['net4e13bCallsites'],['0x4c594c'])
 def test_native_action3_not_action5_or_action4(self):
  sys.path.insert(0,str(ROOT/'disasm'));import pefile
  binary=ROOT/'local/web-data-modern/nfs3.exe';pe=pefile.PE(str(binary))
  self.assertEqual(hashlib.sha256(binary.read_bytes()).hexdigest(),'240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
  for pc,encoding in [(0x4c5942,'ba0b000000b814000000e8bf10feff'),(0x4c5951,'e8aa7ef6ff'),(0x4c5902,'ba20000000b814000000e8ff10feff'),(0x4c598c,'be01000000')]:
   self.assertEqual(pe.get_data(pc-0x400000,len(bytes.fromhex(encoding))),bytes.fromhex(encoding))
 def test_old_policies_untouched(self):
  before=json.loads((ROOT/'local/net4e13b-review-v1/before.json').read_text())
  for n,h in before.items():
   if n.startswith(('experiments/net4','experiments/net1/barrier_admission','include/lib/mutex','src/lib/mutex','src/lib/thread','experiments/modern-glide3','scripts/prepare-net4')):
    self.assertEqual(hashlib.sha256((ROOT/n).read_bytes()).hexdigest(),h,n)
 def test_guards_and_no_native_writes(self):
  text=(ROOT/'experiments/net4e13b/admission.h').read_text()
  for token in ['count==2&&host&&action==3','site==0x4c594c&&timeout==20&&phase==11','meta.depth==1','meta.waiting!=0','net4e8::pendingAdmission(a,c,pc)','net1::barriers::detail::handoff(a,c)','sameArchitecturalCPU(saved,c)','!c.terminate','s->frame==c.ebp','id.count==2&&c.esi==1&&live==1']:
   self.assertIn(token,text)
  for file in ['admission','observe']:
   t=(ROOT/f'experiments/net4e13b/{file}.h').read_text();self.assertNotRegex(t,r'getMemory<[^;]+?\)\s*=(?!=)');self.assertNotIn('sleep(',t)
if __name__=='__main__':unittest.main()
