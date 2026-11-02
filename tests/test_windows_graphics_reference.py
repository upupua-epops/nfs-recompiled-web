import sys
from pathlib import Path
import unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
from windows_graphics_reference import inspect

class WindowsGraphicsReference(unittest.TestCase):
    def test_actual_local_modern_route_and_wrapper(self):
        root=ROOT/'local/resource-audit-egqtxajs/patch-files'
        if not root.exists():self.skipTest('Optional local Windows patch reference missing')
        info=inspect(root)
        rows={r['path']:r for r in info['binaries']}
        driver=rows['drivers/nglide/voodoo2a.dll']
        self.assertEqual(driver['versions']['ProductVersion'],'1.3.0')
        self.assertEqual(driver['sha256'],rows['drivers/glide3x/voodoo2a.dll']['sha256'])
        self.assertEqual(driver['sha256'],rows['drivers/dgvoodoo/voodoo2a.dll']['sha256'])
        self.assertIn('nGlide v1.05',rows['drivers/nglide/glide3x.dll']['versions']['LegalCopyright'])
        self.assertIn('Direct3DCreate9',rows['drivers/nglide/glide3x.dll']['imports']['d3d9.dll'])
        self.assertEqual(info['textureDimensions'],[1<<n for n in range(12)])
        self.assertEqual(info['configuration']['nfs3.ini']['NFS3']['ThrashDriver'],'nglide')
        self.assertEqual(info['configuration']['nfs3.ini']['NFS3']['AllowHugeTextures'],'0')
        self.assertEqual(info['configuration']['drivers/nglide/thrash.ini']['THRASH']['File'],'voodoo2a.dll')
        before={name:row.copy() for name,row in info['files'].items()}
        from modern_inputs import fingerprint
        self.assertEqual(before,{name:fingerprint(root/name) for name in before})

if __name__=='__main__':unittest.main()
