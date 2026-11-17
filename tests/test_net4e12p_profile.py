"""Passive diagnostics retain native instructions and every admission source."""
import hashlib,importlib.util,json,re,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1];sys.path.insert(0,str(ROOT/'scripts'))
spec=importlib.util.spec_from_file_location('p_profile',ROOT/'scripts/prepare-net4e12p-profile.py');profile=importlib.util.module_from_spec(spec);spec.loader.exec_module(profile)
class Passive(unittest.TestCase):
 def test_exact_native_translations(self):
  old=ROOT/'build/net4e12n-menu-profile-v3';new=ROOT/'build/net4e12p-passive-profile-v9';info=profile.verify(new)
  for name in info['files']:
   s=(new/name).read_text()
   if name in ['nfs3hp.27.cpp','nfs3hp.30.cpp','nfs3hp.42.cpp']:
    s=s.removeprefix('#include "net4e12p/observe.h"\n').replace('net4e12p::priorCheckpoint','net4e12n::checkpoint');s=re.sub(r'^    net4e12p::Scope net4e12p_scope\([^\n]+\);\n','',s,flags=re.M);s=re.sub(r'^    net4e12p::checkpoint\([^\n]+\);\n','',s,flags=re.M)
    s=re.sub(r'    \{ net4e12p::CsSite net4e12p_cs\([^\n]+\);\n(    // [^\n]+\n    cpu.ip = [^\n]+\n    cpu.esp -= 4;\n    app->dynamic_call\(cpu.ip, cpu\);\n    if \(cpu.terminate\) return;\n)    \}\n',r'\1',s)
    s,n=re.subn(r'    \{ net4e12p::Scope net4e12p_send_site\([^\n]+\);\n(    // 004c566d[^\n]+\n    cpu.esp -= 4;\n    sub_4a60e0\(app, cpu\);\n    if \(cpu.terminate\) return;\n)    \}\n',r'\1',s);self.assertEqual(n,1 if name.endswith('.30.cpp') else 0)
   self.assertEqual(s,(old/name).read_text(),name)
 def test_all_admissions_unchanged(self):
  before=json.loads((ROOT/'local/net4e12p-review-v1/before.json').read_text())
  for p,h in before.items():
   if p.startswith('experiments/') and (p.endswith('admission.h') or p.endswith('predicate.h')):self.assertEqual(hashlib.sha256((ROOT/p).read_bytes()).hexdigest(),h,p)
 def test_core_operations_not_changed(self):
  before=json.loads((ROOT/'local/net4e12p-review-v1/before.json').read_text())
  for p in ['src/lib/mutex.cpp','src/lib/winapi/kernel32.cpp','src/lib/winapp.cpp','src/lib/pauseaudit.cpp']:
   s=(ROOT/p).read_text();s=s.replace('#include <lib/nativewaitaudit.h>\n','');s=''.join(l for l in s.splitlines(True) if 'nativewaitaudit::' not in l)
   s=re.sub(r'\nextern "C" EMSCRIPTEN_KEEPALIVE unsigned nfs_passive_keys_active\(\)\{[^\n]+\}\n','',s)
   # The export is appended on a new blank line; the original trailing newline
   # is preserved when the one additional export line is removed.
   if p.endswith('pauseaudit.cpp'):s=s.removesuffix('\n')
   self.assertEqual(hashlib.sha256(s.encode()).hexdigest(),before[p],p)
 def test_hooks_read_only_and_nonblocking(self):
  s=(ROOT/'experiments/net4e12p/state.h').read_text()+(ROOT/'experiments/net4e12p/observe.h').read_text()
  for x in ['SDL_Lock','SDL_TryLock','std::mutex','lockContext(','unlockContext(','pendingAdmission(','Sleep(','sleep(','recv(','send(','setTimeout','wait_for']:self.assertNotIn(x,s)
  self.assertNotRegex(s,r'getMemory<[^;]+?\)\s*=(?!=)')
  self.assertIn('version.load(std::memory_order_relaxed)==a',s);self.assertIn('std::array<Thread,12>',s);self.assertIn('std::array<Cell,10>',s);self.assertIn('key!=27',s)
 def test_unrelated_preexisting_files(self):
  before=json.loads((ROOT/'local/net4e12p-review-v1/before.json').read_text());allowed={'CMakeLists.txt','cmake/Web.cmake','scripts/stage-glide3-game-preview.py','experiments/net1/guest.cpp','experiments/modern-glide3/game_preview.cpp','experiments/modern-glide3/game_preview.html','src/lib/mutex.cpp','src/lib/winapi/kernel32.cpp','src/lib/winapp.cpp','src/lib/pauseaudit.cpp'}
  for p,h in before.items():
   if p not in allowed:self.assertEqual(hashlib.sha256((ROOT/p).read_bytes()).hexdigest(),h,p)
if __name__=='__main__':unittest.main()
