"""Exercise the actual CMake preload-path guard; not a DLL/runtime test."""
from pathlib import Path
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
class Glide3ResourceGuard(unittest.TestCase):
 def check_layer(self,glide3,missing=None):
  # Explicit isolated fixtures. No original/local reference files are changed.
  base=Path(tempfile.mkdtemp(prefix='nfs3-glide3-resource-guard-'))
  layer=base/'layer';layer.mkdir();(layer/'modern-layer.json').write_text('{}')
  driver=layer/'drivers/nglide';driver.mkdir(parents=True)
  for name in ['voodoo2a.dll','glide3x.dll','thrash.ini']:
   if name!=missing:(driver/name).write_bytes(b'guard fixture only; not a loadable module')
  text=(ROOT/'cmake/Web.cmake').read_text().split('if(NOT EXISTS "${NFS3_WEB_DATA_DIR}/web-fog-menu.json")',1)[0]
  script=base/'guard.cmake';script.write_text(text)
  return subprocess.run(['cmake',f'-DNFS_GLIDE3_GAME_PREVIEW={glide3}',f'-DNFS3_WEB_DATA_DIR={layer}','-P',str(script)],text=True,capture_output=True)
 def test_complete_glide3_layer(self):
  result=self.check_layer('ON');self.assertEqual(result.returncode,0,result.stderr)
 def test_missing_glide3_inputs_rejected_at_configure(self):
  for name in ['voodoo2a.dll','glide3x.dll','thrash.ini']:
   with self.subTest(name=name):
    result=self.check_layer('ON',name);self.assertNotEqual(result.returncode,0);self.assertIn('Glide3 preview requires drivers/nglide/'+name,result.stderr)
 def test_glide2_does_not_require_glide3_module(self):
  result=self.check_layer('OFF','voodoo2a.dll');self.assertEqual(result.returncode,0,result.stderr)
if __name__=='__main__':unittest.main()
