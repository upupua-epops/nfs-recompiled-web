"""NET-4D3 opt-in guards and preservation of original translated instructions."""
import importlib.util
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('net4d3_profile',ROOT/'scripts/prepare-net4d3-profile.py')
profile=importlib.util.module_from_spec(spec);spec.loader.exec_module(profile)

class Profile(unittest.TestCase):
 def configure(self,flags):
  prefix=(ROOT/'CMakeLists.txt').read_text().split('# options')[0]
  with tempfile.TemporaryDirectory(prefix='net4d3-cmake-') as directory:
   path=Path(directory);(path/'CMakeLists.txt').write_text(prefix)
   return subprocess.run(['cmake','-S',str(path),'-B',str(path/'out'),*flags],capture_output=True,text=True)
 def test_disabled_by_default(self):
  self.assertEqual(self.configure([]).returncode,0)
  self.assertIn('option(NFS_NET4D3_READINESS "Experimental three-endpoint readiness admission only" OFF)',(ROOT/'CMakeLists.txt').read_text())
 def test_reject_unisolated_profile(self):
  result=self.configure(['-DNFS_NET4D3_READINESS=ON'])
  self.assertNotEqual(result.returncode,0);self.assertIn('NET-4D3 requires',result.stderr)
 def test_accept_temporary_profile(self):
  result=self.configure(['-DNFS_NET4D3_READINESS=ON','-DNFS_NET4B_THREE_LOBBY=ON','-DNFS_NET3A_EARLY_QUIT=ON','-DNFS_NET3_AUTOMATIC_ROLE=ON','-DNFS_NET1=ON','-DNFS_NET1_ADDRESS_PROFILE_DIR=/explicit/test/profile','-DNFS_GLIDE3_GAME_PREVIEW=ON','-DNFS_GLIDE3_PERSISTENT_STORAGE=OFF'])
  self.assertEqual(result.returncode,0,result.stderr)
 def test_reject_persistence(self):
  result=self.configure(['-DNFS_NET4D3_READINESS=ON','-DNFS_NET4B_THREE_LOBBY=ON','-DNFS_NET3A_EARLY_QUIT=ON','-DNFS_NET3_AUTOMATIC_ROLE=ON','-DNFS_NET1=ON','-DNFS_NET1_ADDRESS_PROFILE_DIR=/explicit/test/profile','-DNFS_GLIDE3_GAME_PREVIEW=ON','-DNFS_GLIDE3_PERSISTENT_STORAGE=ON'])
  self.assertNotEqual(result.returncode,0)
 def test_native_bodies_preserved(self):
  source=ROOT/'build/net3a-early-quit-profile-v1'
  if not source.exists():self.skipTest('Pinned local overlay unavailable')
  for part in [25,27]:
   before=(source/f'nfs3hp.{part}.cpp').read_text();after=profile.adapt(before,part)
   restored=after.removeprefix('#include "net4d3/admission.h"\n')
   if part==25:
    for pc in [0x49acb1,0x49acc0]:restored=restored.replace(f'net4d3::Scope net4d3_scope(app,cpu,0x{pc:x});',f'net1::BarrierCallScope net2i_scope(app,cpu,0x{pc:x});')
   else:
    restored=restored.replace('net4d3::admit(app,cpu,','net1::barrierAdmission(app,cpu,')
    for pc in profile.HOOKS:restored=restored.replace(f'    net4d3::checkpoint(app,cpu,0x{pc:x});\n','')
   self.assertEqual(restored,before)
   with self.assertRaises(ValueError):profile.adapt(after,part)
 def test_changed_caller_fails(self):
  source=ROOT/'build/net3a-early-quit-profile-v1/nfs3hp.25.cpp'
  if not source.exists():self.skipTest('Pinned local overlay unavailable')
  text=source.read_text().replace('net1::BarrierCallScope net2i_scope(app,cpu,0x49acc0);','CHANGED')
  with self.assertRaises(AssertionError):profile.adapt(text,25)
if __name__=='__main__':unittest.main()
