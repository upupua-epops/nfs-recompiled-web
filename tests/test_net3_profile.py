"""Native-boundary and separate profile acceptance; no game or user database."""
import importlib.util,json,re,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT/'scripts'),str(ROOT/'disasm')]
import pefile
from modern_inputs import fingerprint,LAYOUT
spec=importlib.util.spec_from_file_location('net3_profile',ROOT/'scripts/prepare-net3-role-profile.py')
adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)

class Roles(unittest.TestCase):
    def test_original_native_bytes_and_role_context(self):
        binary=ROOT/'local/resource-audit-egqtxajs/patch-files/nfs3.exe'
        self.assertEqual(fingerprint(binary),LAYOUT['binaries']['nfs3.exe'])
        pe=pefile.PE(str(binary));self.addCleanup(pe.close)
        checked=0
        for part,functions in {11:['43f7e0','43f680'],25:['49e5f0','49e800'],26:['49eed0'],42:['4f5ba0','4f63d0']}.items():
            text=(ROOT/f'build/modern-glide3-game-generation-1080-v1/nfs3hp.{part}.cpp').read_text()
            for function in functions:
                body=text.split('void Application::sub_'+function+'(',1)[1].split('\n}\n',1)[0]
                for pc,raw in re.findall(r'// (00[0-9a-f]{6})  ([0-9a-f]+) ',body):
                    b=bytes.fromhex(raw);self.assertEqual(pe.get_data(int(pc,16)-0x400000,len(b)),b);checked+=1
        self.assertGreater(checked,400)
        self.assertEqual(pe.get_data(0x49e6e3-0x400000,5),bytes.fromhex('e878670500')) # original old-provider cleanup precedes role boundary
        self.assertEqual(pe.get_data(0x49e5fc-0x400000,3),bytes.fromhex('8955f8')) # saved provider argument
        self.assertEqual(pe.get_data(0x49eed5-0x400000,13),bytes.fromhex('833de0227a00030f85bb000000')) # non-session path bypasses release hook

    def test_reversible_hooks_and_unchanged_barriers(self):
        source=ROOT/'build/gfx-net2rs-integration-profile-v1';profile=ROOT/'build/net3-automatic-role-profile-v1'
        info=adapter.verify(profile);self.assertTrue(info['automaticRoles'])
        for part in adapter.ANCHORS:
            name=f'nfs3hp.{part}.cpp';original=(source/name).read_text();out=adapter.adapt(original,part)
            restored=re.sub(r'^    net1::nativeRoleCheckpoint\(app,cpu,0x[0-9a-f]+\);\n','',out,flags=re.M)
            self.assertEqual(restored,original);self.assertEqual(out,(profile/name).read_text())
            with self.assertRaises(ValueError):adapter.adapt(out,part)
        for name in info['files']:
            if name not in ['nfs3hp.25.cpp','nfs3hp.26.cpp']:self.assertEqual((profile/name).read_bytes(),(source/name).read_bytes())
        self.assertEqual(info['summary33Arguments'],[40,33]);self.assertEqual(info['finish7Role'],'HOST/CLIENT')

    def test_preview_is_opt_in_and_temporary(self):
        cache=(ROOT/'build/web-net3-v1/CMakeCache.txt').read_text()
        self.assertIn('NFS_NET3_AUTOMATIC_ROLE:BOOL=ON',cache)
        self.assertIn('NFS_GLIDE3_PERSISTENT_STORAGE:BOOL=OFF',cache)
        self.assertIn('NFS_NET1:BOOL=ON',cache)
        header=(ROOT/'experiments/net1/barrier_admission.h').read_text()
        import subprocess
        baseline=subprocess.check_output(['git','show','81e1041:experiments/net1/barrier_admission.h'],cwd=ROOT,text=True)
        rules=lambda text:re.findall(r'\{0x[^\n]+CallKind::[^\n]+\}',text)
        self.assertEqual(rules(baseline),[r for r in rules(header) if 'EarlyQuit32' not in r])
        guard=lambda text:text.split('inline bool admit(',1)[1].split(' ++handoffs;',1)[0]
        self.assertEqual(guard(header),guard(baseline))

if __name__=='__main__':unittest.main()
