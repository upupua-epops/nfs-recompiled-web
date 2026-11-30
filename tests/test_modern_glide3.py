"""Driver-only boundaries/ABI checks; never loads or executes a game or DLL."""
import json
import os
from pathlib import Path
import subprocess
import shutil
import sys
import tempfile
import unittest
from types import SimpleNamespace

ROOT = Path(__file__).resolve().parents[1]
sys.dont_write_bytecode = True
sys.path[:0] = [str(ROOT), str(ROOT/'scripts'), str(ROOT/'disasm')]
from capstone import Cs, CS_ARCH_X86, CS_MODE_32
from disasm.module import Module
from disasm.subroutine import Subroutine
from modern_glide3 import PROFILE, inspect, verify, verify_generation, source_inputs
from modern_inputs import require_ignored_destination, fingerprint
from glide3_harness import check_collisions, control_layout


class ModernGlide3(unittest.TestCase):
    def test_passive_graphics_launcher(self):
        node=shutil.which('node')
        if not node:self.skipTest('Existing Node unavailable')
        output=subprocess.check_output([node,str(ROOT/'tests/glide3_graphics_launcher.cjs')],cwd=ROOT,text=True)
        self.assertIn('GRAPHICS-LAUNCHER-PASS',output)

    def test_passive_graphics_audit(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            binary=str(Path(tmp)/'graphics-audit')
            subprocess.run([compiler,'-std=c++17','-O2','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_graphics_audit.cpp'),'-o',binary],check=True,capture_output=True)
            output=subprocess.check_output([binary],text=True)
        self.assertIn('GRAPHICS-AUDIT-PASS',output)
        rows=[json.loads(line.split(':',1)[1]) for line in output.splitlines() if line.startswith(('GRAPHICS-AUDIT-SNAPSHOT:','GRAPHICS-AUDIT-BOUNDED:'))]
        self.assertEqual(rows[0]['work'][1],[1025,6150,9]);self.assertTrue(rows[0]['mixedTags'])
        for r in rows:
            self.assertEqual(len(r['stateFields'].split(',')),40)
            self.assertLessEqual(len(r['stateRows']),24);self.assertLessEqual(len(r['textureEvents']),12)
            self.assertTrue(all(len(s['values'])==40 for s in r['stateRows']))
        self.assertEqual(rows[1]['omittedStateVariants'],97)

    def test_retired_fog_preference_migration(self):
        node=shutil.which('node')
        if not node:self.skipTest('Existing Node unavailable')
        output=subprocess.check_output([node,str(ROOT/'tests/fog_preference_retirement.cjs')],cwd=ROOT,text=True)
        self.assertIn('FOG-RETIREMENT-PASS',output)

    def test_isolated_persistence_controller(self):
        node=shutil.which('node')
        if not node:self.skipTest('Existing Node unavailable')
        output=subprocess.check_output([node,str(ROOT/'tests/glide3_persistence.cjs')],cwd=ROOT,text=True)
        self.assertIn('GLIDE3-PERSISTENCE-PASS',output)

    def test_persistent_launcher_restore_gate(self):
        node=shutil.which('node')
        if not node:self.skipTest('Existing Node unavailable')
        output=subprocess.check_output([node,str(ROOT/'tests/glide3_persistent_launcher.cjs')],cwd=ROOT,text=True)
        self.assertIn('GLIDE3-PERSISTENT-LAUNCHER-PASS',output)

    def test_production_draw_sampling_and_concurrent_publication(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            temporary=Path(tmp);(temporary/'emscripten').mkdir()
            (temporary/'emscripten/emscripten.h').write_text('#pragma once\ndouble emscripten_get_now();\n')
            binary=str(temporary/'draw-sampling')
            subprocess.run([compiler,'-std=c++17','-pthread','-Wall','-Wextra','-Werror','-I'+tmp,
                str(ROOT/'tests/glide3_draw_sampling.cpp'),'-o',binary],check=True,capture_output=True)
            output=subprocess.check_output([binary],text=True)
        self.assertIn('DRAW-SAMPLING-PASS',output)
        rows=[json.loads(line.split(':',1)[1]) for line in output.splitlines() if line.startswith(('DRAW-PRODUCTION-MIXED:','DRAW-PRODUCTION-EMPTY:'))]
        for r in rows:
            self.assertEqual(r['timingSchema'],4);d=r['cpuWallMs']['draw']
            self.assertNotIn('total',d);self.assertNotIn('max',d);self.assertIn('independent',d['durationSemantics'])
        d=rows[0]['cpuWallMs']['draw'];self.assertEqual((d['n'],d['fullyTimedCalls'],d['sampledCalls']),(5,3,1))
        self.assertEqual((d['fullyTimedDurationMs'],d['sampledDurationMs']),(.375,.125))
        self.assertIsNone(rows[1]['cpuWallMs']['draw']['observedMaxMs'])

    def test_isolated_draw_duration_sampling(self):
        self.assertIn('if(policy==3){diagnostics::Scope scope(diagnostics::Draw,true);}',
                      (ROOT/'experiments/modern-glide3/triangle_cost_probe.h').read_text())
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            temporary=Path(tmp);(temporary/'emscripten').mkdir()
            (temporary/'emscripten/emscripten.h').write_text('#pragma once\ndouble emscripten_get_now();\n')
            binary=str(temporary/'draw-timing')
            subprocess.run([compiler,'-std=c++17','-pthread','-Wall','-Wextra','-Werror','-DGLIDE3_DRAW_TIMING_AB=1','-I'+tmp,
                str(ROOT/'tests/glide3_draw_timing.cpp'),'-o',binary],check=True,capture_output=True)
            output=subprocess.check_output([binary],text=True)
        self.assertIn('DRAW-TIMING-PASS',output)
        rows={line.split(':',1)[0]:json.loads(line.split(':',1)[1]) for line in output.splitlines() if line.startswith(('DRAW-MIXED:','DRAW-EMPTY:','DRAW-THREADS:','DRAW-DISPATCH-UNCHANGED:'))}
        for row in rows.values():
            self.assertEqual(row['timingSchema'],3)
            self.assertNotIn('total',row['cpuWallMs']['draw']);self.assertNotIn('max',row['cpuWallMs']['draw'])
            self.assertEqual(row['cpuWallMs']['draw']['sampleWeight'],1024)
        mixed=rows['DRAW-MIXED']['cpuWallMs']['draw']
        self.assertEqual((mixed['n'],mixed['fullyTimedCalls'],mixed['sampledPopulation'],mixed['sampledCalls'],mixed['countOnlyControlCalls']),(6,3,2,1,1))
        self.assertEqual((mixed['fullyTimedDurationMs'],mixed['sampledDurationMs']),(.625,.125))
        self.assertIsNone(rows['DRAW-EMPTY']['cpuWallMs']['draw']['sampledObservedMaxMs'])
        d=rows['DRAW-DISPATCH-UNCHANGED']['cpuWallMs']['dispatch']
        self.assertEqual((d['n'],d['fullyTimedCalls'],d['fullyTimedDurationMs']),(1,1,.125))

    def test_dispatch_duration_sampling(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            temporary=Path(tmp);(temporary/'emscripten').mkdir()
            (temporary/'emscripten/emscripten.h').write_text('#pragma once\ndouble emscripten_get_now();\n')
            binary=str(temporary/'dispatch-timing')
            subprocess.run([compiler,'-std=c++17','-pthread','-Wall','-Wextra','-Werror','-I'+tmp,
                str(ROOT/'tests/glide3_dispatch_timing.cpp'),'-o',binary],check=True,capture_output=True)
            output=subprocess.check_output([binary],text=True)
        self.assertIn('DISPATCH-TIMING-PASS',output)
        rows={line.split(':',1)[0]:json.loads(line.split(':',1)[1]) for line in output.splitlines() if line.startswith(('DISPATCH-MIXED:','DISPATCH-EMPTY:','DISPATCH-THREADS:','DISPATCH-FULL:'))}
        for row in rows.values():
            self.assertEqual(row['timingSchema'],4)
            dispatch=row['cpuWallMs']['dispatch']
            self.assertNotIn('total',dispatch);self.assertNotIn('max',dispatch)
            self.assertEqual(dispatch['sampleWeight'],1024)
        mixed=rows['DISPATCH-MIXED']['cpuWallMs']['dispatch']
        self.assertEqual((mixed['n'],mixed['sampledCalls'],mixed['fullyTimedCalls']),(4,1,2))
        self.assertEqual((mixed['sampledDurationMs'],mixed['fullyTimedDurationMs']),(0.125,0.25))
        self.assertIsNone(rows['DISPATCH-EMPTY']['cpuWallMs']['dispatch']['observedMaxMs'])
        full=rows['DISPATCH-FULL']['cpuWallMs']['dispatch']
        self.assertEqual((full['n'],full['fullyTimedCalls'],full['fullyTimedDurationMs']),(2,2,.5))

    def test_sampled_cost_audit(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            binary=str(Path(tmp)/'cost-audit')
            subprocess.run([compiler,'-std=c++17','-pthread','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_cost_audit.cpp'),'-o',binary],check=True,capture_output=True)
            self.assertIn('COST-AUDIT-PASS',subprocess.check_output([binary],text=True))

    def test_native_cost_provenance_anchors(self):
        import importlib.util,re
        from disasm import pefile
        from modern_inputs import LAYOUT
        spec=importlib.util.spec_from_file_location('cost_adapter',ROOT/'scripts/prepare-glide3-game-preview.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        base=ROOT/'build/modern-fog-menu-v2/disassembly_modern'
        if not base.exists():self.skipTest('Pinned game generation unavailable')
        for part in (4,8,28,29,30,31):
            source=(base/f'nfs3hp.{part}.cpp').read_text();adapted=adapter.adapt_cost_audit(source,part)
            restored=''.join(line for line in adapted.splitlines(keepends=True) if 'cost-audit' not in line)
            self.assertEqual(restored,source)
        exe=ROOT/'local/resource-audit-egqtxajs/patch-files/nfs3.exe'
        self.assertEqual(fingerprint(exe),LAYOUT['binaries']['nfs3.exe'])
        pe=pefile.PE(str(exe))
        try:
            pins={0x41ba94:'a130d85d00',0x4c74a0:'8b3a',0x4c77bc:'8b02',0x434979:'ff9280075f00',
                  0x4bbba0:'6089e583ec08',0x4c7610:'535152',0x4bc315:'e886f8ffff',
                  0x4bbcd8:'89f0',0x4bbcda:'e891e20000',0x43496a:'8b4102c1f810',0x4c7567:'89fae92affffff',
                  0x4b9d48:'e8d326feff',0x4b9d15:'e85627feff',0x4ba301:'e81a21feff',0x4bb5c2:'e8590efeff',0x4bb58d:'e8de0efeff',0x49c44b:'e88085f9ff'}
            for pc,expected in pins.items():self.assertEqual(pe.get_data(pc-0x400000,len(bytes.fromhex(expected))).hex(),expected)
        finally:pe.close()

    def test_nonblocking_race_snapshot(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            binary=str(Path(tmp)/'snapshot')
            subprocess.run([compiler,'-std=c++17','-pthread','-Wall','-Wextra','-Werror',
                '-I'+str(ROOT/'include'),str(ROOT/'tests/glide3_log_snapshot.cpp'),'-o',binary],check=True,capture_output=True)
            self.assertIn('RACE-SNAPSHOT-PASS',subprocess.check_output([binary],text=True,timeout=15))

    def test_log_download_fallbacks(self):
        node=shutil.which('node')
        if not node:self.skipTest('Existing Node unavailable')
        result=subprocess.run([node,str(ROOT/'tests/glide3_log_download.cjs')],cwd=ROOT,check=True,capture_output=True,text=True)
        self.assertIn('LOG-DOWNLOAD-PASS',result.stdout)

    def test_bounded_native_visibility_audit(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            binary=str(Path(tmp)/'view-audit')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_native_visibility.cpp'),'-o',binary],check=True,capture_output=True)
            output=subprocess.check_output([binary],text=True)
        self.assertIn('NATIVE-VISIBILITY-AUDIT-PASS',output)
        values={line.split(':',1)[0]:json.loads(line.split(':',1)[1]) for line in output.splitlines() if line.startswith('VISIBILITY-')}
        medium=values['VISIBILITY-MEDIUM']['views'][0]
        self.assertEqual(medium['cutoffNearFar'],[275,61,83])
        self.assertEqual(medium['window']['resolvedLOD'],[1,1,1])
        self.assertEqual((medium['window']['reserved'],medium['window']['bufferReject'],medium['window']['lodChanges']),(2,1,1))
        self.assertEqual(values['VISIBILITY-EMPTY-WINDOW']['views'][0]['window']['reserved'],0)
        full=values['VISIBILITY-FULL']['views'][0]
        self.assertEqual(full['cutoffNearFar'],[500,500,500])
        self.assertEqual((full['nativeEpoch'],full['nativeEpochTotal']['reserved']),(1,1))
        self.assertEqual(values['VISIBILITY-FULL']['nativeEpochChangesDroppingPartialCounts'],1)
        views=values['VISIBILITY-SEPARATE-VIEWS']['views']
        self.assertEqual([v['cutoffNearFar'] for v in views],[[500,500,500],[200,44,60]])
        self.assertEqual([v['window']['reserved'] for v in views],[0,1])
        self.assertEqual([v['nativeEpochTotal']['reserved'] for v in views],[1,1])
        bounded=values['VISIBILITY-BOUNDED'];self.assertEqual(len(bounded['recentEvents']),32)
        self.assertEqual((bounded['invalid'],bounded['unknownViews']),(1,1))
        self.assertFalse(values['VISIBILITY-NEW-CONFIGURATION']['views'][0]['observed'])
        # Remove observer calls to recover byte-for-byte the original translated
        # source. The native flags, registers and instructions stay intact.
        import importlib.util,re
        spec=importlib.util.spec_from_file_location('view_adapter',ROOT/'scripts/prepare-glide3-game-preview.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        source_path=ROOT/'build/modern-fog-menu-v2/disassembly_modern/nfs3hp.4.cpp'
        if source_path.exists():
            source=source_path.read_text()
            adapted=adapter.adapt_visibility_audit(source)
            restored=re.sub(r'    glide3_race::observeVisibility\(app,cpu,0x[0-9a-f]+\);\n','',adapted.replace('#include "race_clock_bridge.h"\n','').replace('    glide3_race::NativeBlockScope nativeBlockScope;\n',''))
            self.assertEqual(restored,source)
    def test_active_texture_ownership_proof(self):
        import re
        folder=ROOT/'experiments/modern-glide3'
        # Runtime files may select TMU0 only. Foreign-unit writes belong solely
        # to opt-in probe fixtures, outside the proven owned drawing interval.
        writes=[]
        for source in folder.iterdir():
            if source.suffix not in ['.h','.cpp'] or source.name.endswith('_probe.h') or source.name in ['gl_diagnostics.h','loader_harness.cpp']:continue
            for argument in re.findall(r'glActiveTexture\(([^)]+)\)',source.read_text()):
                self.assertEqual(argument,'GL_TEXTURE0',source.name)
                writes.append(source.name)
        self.assertEqual(writes,['draw_pipeline.h']*3)
        pipeline=(folder/'draw_pipeline.h').read_text()
        self.assertIn('delta.texture && (delta.full || !diagnostics::textureUnitReuse)',pipeline)
        self.assertIn('applied=false;beginSamplingEpoch()',pipeline)
        self.assertIn('serializedLease=false;applied=false;',pipeline)
        bridge=(folder/'serialized_bridge.h').read_text()
        self.assertIn('app.setExecutionRelease(beforeExecutionRelease)',bridge)
        self.assertIn('app.setGraphicsInterop(hostGraphicsInterop)',bridge)
        self.assertIn('app.renderOwner.load()==SDL_GetCurrentThreadID())app.endRenderEpoch()',bridge)
        self.assertIn('raster->endSerializedLease()',bridge)

    def test_texture_object_sampling(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            binary=str(Path(tmp)/'sampling')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_texture_sampling.cpp'),'-o',binary],check=True,capture_output=True)
            self.assertIn('TEXTURE-SAMPLING-PASS',subprocess.check_output([binary],text=True))

    def test_delta_states_and_epoch_proof(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            binary=str(Path(tmp)/'delta')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_state_delta.cpp'),'-o',binary],check=True,capture_output=True)
            self.assertIn('GLIDE3-STATE-DELTA-PASS',subprocess.check_output([binary],text=True))

    def test_owned_vertex_batch_and_graphics_config(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            path=str(Path(tmp)/'batch')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_vertex_batch.cpp'),'-o',path],check=True,capture_output=True)
            self.assertIn('GLIDE3-VERTEX-BATCH-PASS',subprocess.check_output([path],text=True))

    def test_race_graphics_bindings_against_native_menu(self):
        from disasm import pefile
        exe=ROOT/'local/resource-audit-egqtxajs/patch-files/nfs3.exe'
        if not exe.exists():self.skipTest('Optional pinned Modern image missing')
        import struct
        pe=pefile.PE(str(exe))
        expected={'cardetail':0x6fbc1c,'mirrorlevel':0x6fd1d8,'viewlevel':0x6fbc28,'hrzlevel':0x6fbc2c,
                  'sfxlevel':0x6fbc30,'fog':0x6fd1d4,'carlight':0x6fbc20,'carchrome':0x6fbc24,
                  'zbuffer':0x6fbc34,'projtex':0x6fbc3c,'viewangle':0x6fbc40,'tracklight':0x6fbc44,
                  'perspect':0x6fbc48,'widescreen':0x6fbc4c,'mirror':0x6fbc5c,'rearcamera':0x6fd1cc}
        actual={}
        try:
            for i in range(119):
                name,_,_,_,variable=struct.unpack('<5I',pe.get_data(0x5563e8-0x400000+i*20,20))
                key=pe.get_string_at_rva(name-0x400000).decode('ascii')
                if key in expected:actual[key]=variable
        finally:pe.close()
        self.assertEqual(actual,expected)

    def test_passive_race_clock(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            executable=str(Path(tmp)/'race-clock')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_race_clock.cpp'),'-o',executable],check=True,capture_output=True)
            result=subprocess.run([executable],check=True,capture_output=True,text=True)
            self.assertIn('GLIDE3-RACE-CLOCK-PASS',result.stdout)

    def test_native_packed_720_resolution_contract(self):
        from disasm import pefile
        path=ROOT/'local/resource-audit-egqtxajs/patch-files/drivers/nglide/voodoo2a.dll'
        if not path.exists():self.skipTest('Pinned local driver unavailable')
        self.assertEqual(fingerprint(path)['sha256'],PROFILE['sha256'])
        pe=pefile.PE(str(path));decoder=Cs(CS_ARCH_X86,CS_MODE_32)
        try:
            # Native enumeration decodes packed dimensions and retains the
            # original word for grSstWinOpen, not the old Glide2 private enum.
            checks={0x1adf:'cmp edx, 0x17',0x1ae4:'mov ax, word ptr [esp]',
                    0x1ae8:'mov bx, word ptr [esp + 2]',0x1b1b:'mov dword ptr [ebp - 0x10], edx',
                    0x2145:'mov edi, dword ptr [ecx*8 + 0x60012cd0]',
                    0x1b67:'inc dword ptr [0x6000fd4c]'}
            for rva,want in checks.items():
                ins=next(decoder.disasm(pe.get_data(rva,16),0x60000000+rva))
                self.assertEqual(ins.mnemonic+' '+ins.op_str,want)
        finally:pe.close()

    def test_race_clock_native_consumer_pins(self):
        from modern_inputs import LAYOUT
        exe=ROOT/'local/resource-audit-egqtxajs/patch-files/nfs3.exe'
        if not exe.exists():self.skipTest('Local verified Modern executable unavailable')
        from disasm import pefile
        self.assertEqual(fingerprint(exe),LAYOUT['binaries']['nfs3.exe'])
        pe=pefile.PE(str(exe));decoder=Cs(CS_ARCH_X86,CS_MODE_32)
        try:
            pins={0x4c4a9c:'inc dword ptr [0x7d3684]',0x4c491c:'mov dword ptr [0x7d3680], edi',
                  0x483113:'mov eax, dword ptr [0x7d3684]',0x483118:'mov ecx, dword ptr [edi + 0x238]',
                  0x483120:'sub eax, ecx',0x483128:'mov dword ptr [0x72522c], eax',
                  0x48326f:'mov eax, dword ptr [0x72522c]',0x48977e:'mov edx, ebx',
                  0x489779:'mov esi, 0x40',0x489785:'idiv esi',0x489787:'mov ebx, 0x3c'}
            pins.update({0x4c4e98:'mov eax, dword ptr [0x560104]',0x4c4e9d:'add eax, eax',
                         0x4c4ee5:'cmp eax, 0x10',0x4c5249:'jmp 0x4c4ef4',0x4c545c:'inc dword ptr [0x7d36b0]',
                         0x4c5462:'jmp 0x4c52c0',0x48ed87:'cmp eax, 0xfffffc18',
                         0x48ed9c:'inc esi',0x48eda2:'mov dword ptr [0x55e2d0], esi',
                         0x42dc65:'inc dword ptr [0x5efdf4]',0x42dc7f:'inc dword ptr [0x5efdf8]'})
            for address,expected in pins.items():
                instruction=next(decoder.disasm(pe.get_data(address-0x400000,16),address))
                self.assertEqual(instruction.mnemonic+' '+instruction.op_str,expected)
            for address in [0x4c4615,0x4c461b,0x4c4774,0x4c477a,0x4c4c31,0x4c4c78,
                            0x4c4cb3,0x4c4d02,0x4c4d44,0x4c4dbe,0x4c4f63,0x4c4f7e,0x4c542e]:
                instruction=next(decoder.disasm(pe.get_data(address-0x400000,16),address))
                self.assertEqual(instruction.mnemonic,'mov')
                self.assertIn(instruction.op_str.split(',')[0],['dword ptr [0x7d36a0]','dword ptr [0x7d36a8]'])
        finally:pe.close()
        original=ROOT/'build/modern-fog-menu-v2/disassembly_modern/nfs3hp.30.cpp'
        if original.exists():
            import importlib.util
            spec=importlib.util.spec_from_file_location('race_adapter',ROOT/'scripts/prepare-glide3-game-preview.py')
            adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
            source=original.read_text();adapted=adapter.adapt_race_clock(source,30)
            # Two native stores are also emitted in alternate entry bodies;
            # both representations must observe the same transition.
            self.assertEqual(adapted.count('glide3_race::sample(app,false);'),15)
            restored=adapted.replace('#include "race_clock_bridge.h"\n','').replace('    glide3_race::NativeBlockScope nativeBlockScope;\n','').replace('    glide3_race::sample(app,false);\n','').replace('    glide3_race::sample(app,true);\n','').replace('    glide3_race::Scope raceClockScope;\n','').replace('    glide3_race::UpdateScope worldElapsedScope;\n','').replace('    glide3_race::inputResync(app);\n','')
            self.assertEqual(source,restored) # Native instructions/CPU writes untouched
    def test_gpu_state_equality_without_browser(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            executable=str(Path(tmp)/'gpu-state')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_state_reuse.cpp'),'-o',executable],check=True,capture_output=True)
            result=subprocess.run([executable],check=True,capture_output=True,text=True)
            self.assertIn('GLIDE3-STATE-REUSE-PASS',result.stdout)
    def test_program_uniform_lifetime_without_browser(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing native C++ compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            executable=str(Path(tmp)/'program-uniforms')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_program_uniforms.cpp'),'-o',executable],check=True,capture_output=True)
            result=subprocess.run([executable],check=True,capture_output=True,text=True)
            self.assertIn('GLIDE3-PROGRAM-UNIFORMS-PASS',result.stdout)
    def test_native_line_ABI_and_historical_depth(self):
        root=ROOT/'local/resource-audit-egqtxajs/patch-files'
        if not (root/'drivers/nglide/glide3x.dll').exists():self.skipTest('Local reference not supplied')
        from glide3_line_reference import inspect
        evidence=inspect(root)
        self.assertEqual(sum(len(item['pins']) for item in evidence.values()),15)
    def test_line_contract_without_browser(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing native C++ compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            executable=str(Path(tmp)/'glide3-line')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_line.cpp'),'-o',executable],check=True,capture_output=True)
            result=subprocess.run([executable],check=True,capture_output=True,text=True)
            self.assertIn('GLIDE3-LINE-CPU-PASS',result.stdout)
    def test_historical_windows_argb4444_conversion(self):
        path=ROOT/'local/resource-audit-egqtxajs/patch-files'
        if not (path/'drivers/nglide/glide3x.dll').exists():self.skipTest('Local proprietary reference not supplied')
        from glide3_argb4444_reference import inspect
        result=inspect(path)
        self.assertEqual(len(result['pins']),19)
        self.assertIn('nibble*17',result['conversion'])
    def test_argb4444_contract_without_browser(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing native C++ compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            executable=str(Path(tmp)/'glide3-argb4444')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_argb4444.cpp'),'-o',executable],check=True,capture_output=True)
            result=subprocess.run([executable],check=True,capture_output=True,text=True)
            self.assertIn('GLIDE3-ARGB4444-CPU-PASS',result.stdout)
    def test_native_mad_blit_fixture(self):
        exe=ROOT/'local/resource-audit-egqtxajs/patch-files/nfs3.exe'
        if not exe.exists():self.skipTest('Local proprietary reference not supplied')
        import importlib.util
        spec=importlib.util.spec_from_file_location('mad_blit_fixture',ROOT/'scripts/generate-mad-blit-probe.py')
        fixture=importlib.util.module_from_spec(spec);spec.loader.exec_module(fixture)
        with tempfile.TemporaryDirectory(dir=ROOT/'build') as tmp:
            out=Path(tmp)/'fixture';fixture.generate(exe,out)
            info=json.loads((out/'evidence.json').read_text())
            self.assertEqual(info['instructions'],781)
            self.assertEqual(len(info['ranges']),7)
            self.assertEqual(info['input']['sha256'],'240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
            with self.assertRaises(ValueError):fixture.generate(exe,out)
            dummy=Path(tmp)/'invalid.exe';dummy.write_bytes(b'not-the-game')
            with self.assertRaises(ValueError):fixture.generate(dummy,Path(tmp)/'rejected')
    def test_native_input_initialization_fixture(self):
        exe=ROOT/'local/resource-audit-egqtxajs/patch-files/nfs3.exe'
        if not exe.exists():self.skipTest('Local proprietary reference not supplied')
        import importlib.util
        spec=importlib.util.spec_from_file_location('input_init_fixture',ROOT/'scripts/generate-glide3-input-init-probe.py')
        fixture=importlib.util.module_from_spec(spec);spec.loader.exec_module(fixture)
        with tempfile.TemporaryDirectory(dir=ROOT/'build') as tmp:
            out=Path(tmp)/'fixture';fixture.generate(exe,out)
            evidence=json.loads((out/'evidence.json').read_text())
            self.assertEqual(evidence['input']['sha256'],'240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
            self.assertEqual(len(evidence['instructions']),71)
            actual={r['pc']:r['instruction'] for r in evidence['instructions']}
            for pc,instruction in {'0x434f8c':'push 0x554ee4','0x434f91':'push 0x500',
                '0x434f9d':'call dword ptr cs:[0x53454c]','0x434fa5':'call 0x533ee0',
                '0x434fac':'je 0x434fb6','0x434fb6':'call 0x4350a0',
                '0x4350b3':'call 0x434f20','0x533ee0':'jmp dword ptr [0x5347b8]'}.items():self.assertEqual(actual[pc],instruction)
            source=(out/'native_input_init.h').read_text()
            self.assertIn('sub_4350a0(app, cpu)',source)
            self.assertIn('sub_434f20(app, cpu)',source)
            with self.assertRaises(ValueError):fixture.generate(exe,out)
    def test_fog_original_contract_without_browser(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing native C++ compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            executable=str(Path(tmp)/'glide3-fog')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_fog_contract.cpp'),'-o',executable],check=True,capture_output=True)
            result=subprocess.run([executable],check=True,capture_output=True,text=True)
            self.assertIn('GLIDE3-FOG-CPU-PASS',result.stdout)
    def test_game_constructor_adapter(self):
        import importlib.util
        spec=importlib.util.spec_from_file_location('game_preview_adapter',ROOT/'scripts/prepare-glide3-game-preview.py')
        adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
        source='Application::Application(const char* appName)\n    :   WinApplication(appName, 0x401000, { { segment, 0x401000, 4096 } })\n{ }\n'
        adapted=adapter.adapt_constructor(source)
        self.assertIn('WinApplication(appName, 0x401000, glide3GameSections({ { segment, 0x401000, 4096 } }))',adapted)
        for invalid in ('',source+source,source.replace('0x401000, {','0x401001, {',1)):
            with self.assertRaises(ValueError):adapter.adapt_constructor(invalid)
        movie='void Application::sub_4fdc90(WinApplication* app, x86::CPU& cpu)\n{\n    NFS2_USE(app);\n}\n'
        traced=adapter.adapt_movie_trace(movie)
        self.assertEqual(traced.count('Glide3MovieBlitTrace imageTrace(app,cpu);'),1)
        self.assertIn(movie.split('{\n',1)[1],traced)
        for invalid in ('',movie+movie):
            with self.assertRaises(ValueError):adapter.adapt_movie_trace(invalid)

    def test_temporary_game_launcher_without_browser(self):
        node=shutil.which('node')
        if not node:
            candidates=sorted((Path(os.environ.get('NFS_EMSDK',ROOT/'.build-tools/emsdk'))/'node').glob('*/bin/node'))
            node=str(candidates[-1]) if candidates else None
        if not node:self.skipTest('Existing Node unavailable')
        result=subprocess.run([node,'tests/glide3_temporary_launcher.cjs'],cwd=ROOT,text=True,capture_output=True,check=True)
        self.assertIn('GLIDE3-TEMPORARY-LAUNCHER-PASS',result.stdout)

    def test_argb1555_contract_without_browser(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing native C++ compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            executable=str(Path(tmp)/'glide3-argb1555')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_argb1555.cpp'),'-o',executable],check=True,capture_output=True)
            result=subprocess.run([executable],check=True,capture_output=True,text=True)
            self.assertIn('GLIDE3-ARGB1555-CPU-PASS',result.stdout)

    def test_precision_and_normal_open_contract_without_browser(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing native C++ compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            executable=str(Path(tmp)/'glide3-precision')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_precision_contract.cpp'),'-o',executable],check=True,capture_output=True)
            result=subprocess.run([executable],check=True,capture_output=True,text=True)
            self.assertIn('GLIDE3-PRECISION-PASS',result.stdout)

    def test_pinned_windows_precision_and_dither(self):
        from glide3_precision_reference import inspect
        directory=ROOT/'local/resource-audit-egqtxajs/patch-files'
        if not directory.exists():self.skipTest('Local reference unavailable')
        result=inspect(directory)
        self.assertIn('Glide1/2 -> TRUE',result['dither'])
        self.assertEqual(result['constants']['0xfd02c'],2**-16)

    def test_draw_contract_without_browser(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing native C++ compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            executable=str(Path(tmp)/'glide3-draw')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_draw_contract.cpp'),'-o',executable],check=True,capture_output=True)
            result=subprocess.run([executable],check=True,capture_output=True,text=True)
            self.assertIn('GLIDE3-DRAW-CONTRACT-PASS',result.stdout)
    def test_resource_contract_without_browser(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing native C++ compiler unavailable; no installation')
        with tempfile.TemporaryDirectory() as tmp:
            executable=str(Path(tmp)/'glide3-resources')
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_resources.cpp'),'-o',executable],check=True,capture_output=True)
            result=subprocess.run([executable],check=True,capture_output=True,text=True)
            self.assertIn('GLIDE3-RESOURCES-PASS',result.stdout)

    def test_local_identity_routing_and_capability_group(self):
        path=ROOT/'local/resource-audit-egqtxajs/patch-files/drivers/nglide/voodoo2a.dll'
        if not path.exists(): self.skipTest('Local proprietary reference not supplied')
        import struct
        pe=verify(path)
        try:
            records=[]
            for rva in range(0x18b0,0x18d8,8):
                name,flags=struct.unpack('<II',pe.get_data(rva,8))
                records.append((pe.get_string_at_rva(name-0x60000000).decode() if name else '',flags))
            self.assertEqual(records,[('Voodoo Graphics',0x10000),('Voodoo Rush',0x101),
                ('Voodoo2',0x10002),('Voodoo Banshee',0x103),('',0x104)])
            self.assertEqual(pe.get_data(0x10108,1),b'\x0a') # THRASH format4 -> RGB565
            self.assertEqual(pe.get_data(0x10107,1),b'\x0b') # THRASH format3 -> ARGB1555
            self.assertEqual(pe.get_data(0x1010b,1),b'\x0c') # THRASH format7 -> ARGB4444
            for rva,text in [(0xf478,b'PALETTE6666'),(0x10cf8,b'PIXEXT'),(0x10ce8,b'grSstWinOpenExt'),(0xf4a0,b'3.00')]:
                self.assertEqual(pe.get_string_at_rva(rva),text)
            decoder=Cs(CS_ARCH_X86,CS_MODE_32)
            pins={0x1902:'call 0x600047c0',0x1937:'push 0x11',0x1953:'push 0xc',0x1973:'push 0xe',
                0x1995:'call dword ptr [0x600110b0]',0x199f:'call dword ptr [0x600110ac]',
                0x19b9:'push 0xa0',0x1a01:'call dword ptr [0x600127c4]',
                0x1dc7:'push 0xa4',0x1df9:'call 0x600047c0',0x2177:'call dword ptr [0x6001101c]',
                0x21c0:'push 0x26',0x2236:'call dword ptr [0x600110a0]',
                0x2aff:'cmp eax, 0x19',0x2c58:'jbe 0x600031b7',0x31bf:'mov dword ptr [0x6000fcb8], eax',
                0x24ce:'call 0x60002110',0x37ba:'add ebx, 0x8000000',
                0x37c6:'add ecx, 0x4000000',0x37d9:'fmul dword ptr [esp]',
                0x3892:'call dword ptr [0x600114f8]',0x2569:'call dword ptr [0x600110a4]',
                0x2557:'mov al, byte ptr [edx + 0x60010104]',
                0x21f9:'mov dword ptr [0x600127dc], 4',
                0x1596:'sar eax, 2',0x15b7:'and eax, 3',0x15c2:'fdivp st(1)',
                0x2bbb:'push ebx',0x2bbc:'call dword ptr [0x60011074]',
                0x2d78:'push 2',0x2d7d:'call dword ptr [0x60011070]',
                0x2d99:'call 0x600015d0',0x2dc2:'call dword ptr [0x60011074]',
                0x2de7:'call dword ptr [0x6001106c]',0x3110:'push 2',
                0x37c0:'mov dword ptr [eax + 0xc], ecx',
                0x266a:'mov dword ptr [esp], edx',0x268c:'dec eax',0x268e:'push 0',
                0x26ab:'call dword ptr [0x600110dc]',0x26b1:'cmp dword ptr [ebx + 0xc], 8',
                0x26c7:'dec esi',0x26c8:'shl eax, cl',0x26cc:'add ebp, eax',
                0x3011:'call dword ptr [0x60011058]',0x3017:'push 7',
                0x2e1b:'push ebx',0x2e1c:'call dword ptr [0x60011058]',0x2e22:'push 4',
                0x2705:'xor eax, eax',0x270a:'call 0x60002660',0x275f:'call 0x600046b0',
                0x26ab:'call dword ptr [0x600110dc]',0x27aa:'call dword ptr [0x600110b4]'}
            for rva,text in pins.items():
                i=next(decoder.disasm(pe.get_data(rva,15),0x60000000+rva))
                self.assertEqual(i.mnemonic+' '+i.op_str,text,hex(rva))
        finally:pe.close()

    def test_local_lifecycle_and_query_callsites(self):
        path=ROOT/'local/resource-audit-egqtxajs/patch-files/drivers/nglide/voodoo2a.dll'
        if not path.exists(): self.skipTest('Local proprietary reference not supplied')
        pe=verify(path)
        try:
            decoder=Cs(CS_ARCH_X86,CS_MODE_32)
            pins={0x10e7:'call dword ptr [0x60011010]',0x10ed:'push 0x60001880',
                0x10f2:'call dword ptr [0x600110d8]',0x1111:'call dword ptr [0x60011014]',
                0x1e68:'push 0xf',0x1e6a:'call dword ptr [0x600110c0]',
                0x1e70:'mov edx, eax',0x1e7a:'cmp eax, dword ptr [esp]',
                0x1e7d:'jl 0x60001e87',0x1e7f:'mov eax, edx',
                0x1e88:'call dword ptr [0x60011018]',0x1f4f:'call dword ptr [0x600110c0]',
                0x18e8:'push 0xa1',0x18ed:'call dword ptr [0x600110c4]'}
            for rva,expected in pins.items():
                i=next(decoder.disasm(pe.get_data(rva,15),0x60000000+rva))
                self.assertEqual(i.mnemonic+' '+i.op_str,expected,hex(rva))
        finally:pe.close()

    def test_harness_rejects_image_and_method_collisions(self):
        good=[(0x1001000,0x1000),(0x1010000,0x1000)]
        check_collisions(good,[0x1001000,0x70000000],[(0x400000,0x700000)],[0x400a00])
        for sections,methods,control,control_methods in [
            ([(0x1000,4096),(0x1800,4096)],[],[],[]),
            (good,[0x70000000,0x70000000],[],[]),
            (good,[0x70000000],[],[0x70000000]),
            (good,[],[(0x1000000,0x2000)],[]),
            ([(0x70000000,4096)],[0x70000001],[],[])]:
            with self.subTest(sections=sections,methods=methods):
                with self.assertRaisesRegex(ValueError,'overlap|collision|collides'):
                    check_collisions(sections,methods,control,control_methods)

    def test_local_operational_layout_is_checked_not_assumed(self):
        directory=ROOT/'build/modern-fog-menu-v2/disassembly_modern'
        if not directory.exists(): self.skipTest('Local operational translation unavailable')
        sections,methods=control_layout(directory)
        self.assertEqual(len(sections),21)
        self.assertEqual(max(a+n for a,n in sections),0xab8600)
        self.assertIn(0x400a00,methods)

    def test_other_binary_rejected_before_translation(self):
        with tempfile.TemporaryDirectory() as temp:
            path = Path(temp)/'wrong.dll'
            path.write_bytes(b'MZ' + bytes(100))
            with self.assertRaisesRegex(ValueError, 'fingerprint'):
                verify(path)

    def test_profile_is_separate_and_bounds_do_not_overlap(self):
        self.assertEqual(PROFILE['namespace'], 'modern_glide3_thrash')
        self.assertNotIn('voodoo2a', PROFILE['namespace'])
        previous = 0
        for a,b,reason in PROFILE['dataRangesRVA']:
            self.assertLess(a,b)
            self.assertGreaterEqual(a,previous)
            self.assertTrue(reason)
            previous = b

    def test_existing_output_cannot_be_overwritten(self):
        with self.assertRaisesRegex(ValueError,'overwrite'):
            require_ignored_destination(ROOT/'build')

    def test_generated_manifest_detects_changes_and_extra_files(self):
        with tempfile.TemporaryDirectory() as temp:
            directory = Path(temp)
            (directory/'src').mkdir()
            source = directory/'src/test.cpp'
            source.write_text('// synthetic fixture\n')
            report = {'profile':PROFILE['profile'], 'generatorInputs':source_inputs(),
                      'files':{'src/test.cpp':fingerprint(source)}}
            (directory/'generation-info.json').write_text(json.dumps(report))
            verify_generation(directory)
            source.write_text('// altered fixture\n')
            with self.assertRaisesRegex(ValueError,'manifest'):
                verify_generation(directory)
            source.write_text('// synthetic fixture\n')
            (directory/'src/extra.cpp').write_text('// extra fixture\n')
            with self.assertRaisesRegex(ValueError,'manifest'):
                verify_generation(directory)

    def test_guest_structures_and_signature_widths(self):
        contracts = json.loads((ROOT/'experiments/modern-glide3/contracts.json').read_text())
        self.assertEqual(len(contracts['functions']),56)
        self.assertEqual(len({name for name,_,_ in contracts['functions']}),56)
        for _,result,parameters in contracts['functions']:
            self.assertIn(result,['V','U','I','P','B'])
            self.assertTrue(all(p in ['U','I','P','B','A','F'] for p in parameters))
        structures = contracts['structures']
        self.assertEqual(structures['GrTexInfo']['size'],20)
        self.assertEqual(structures['GrTexInfo']['fields']['dataGuestPointer'],16)
        self.assertEqual(structures['ObservedDriverVertex']['size'],32)
        self.assertEqual(structures['ObservedDriverVertex']['fields']['s0'],24)

    def test_alternate_entry_executes_both_paths(self):
        # Same overlapping TEST/MOV idiom as RVAs 0x48c8/0x48fd. TEST skips
        # MOV on fallthrough; JECXZ enters MOV inside TEST's immediate.
        decoder = Cs(CS_ARCH_X86, CS_MODE_32)
        decoder.detail = True
        blob = bytes.fromhex('e30266a989cfc3')
        owner = SimpleNamespace(read_section_data=lambda *args: b'\x00\x00')
        sub = Subroutine(owner,None,b'',b'',[],False)
        for i in decoder.disasm(blob,0x1000):
            sub.add_instruction(i)
            if i.address < 0x1004 < i.address+i.size:
                sub.add_split_instruction(0x1004)
                for alternate in decoder.disasm(blob[4:6],0x1004):
                    sub.add_instruction(alternate)
        labels = {t for _,t in sub.static_labels}
        code = []
        for i in sub.instructions:
            if i.address in labels:
                code.append('L_0x%08x:' % i.address)
            if i.mnemonic != 'ret':
                i.precious_flags = True
                code += Module.generate(None,i,(0x1000,0x1007),{})
            else:
                code.append('return;')
        text = '''#include <cassert>
#define __EMSCRIPTEN__ 1
#define MMX_H_ 1
namespace x86 { struct MMX {}; }
#include <cpu.h>
void run(x86::CPU& cpu) {
CODE
}
int main() {
 x86::CPU cpu{}; cpu.init(0,0); cpu.eax=0x8000;
 cpu.ecx=7; cpu.edi=99; run(cpu);
 assert(cpu.ecx==7 && cpu.edi==99 && !cpu.flags.zf && cpu.flags.sf);
 cpu.ecx=0; cpu.edi=99; run(cpu);
 assert(cpu.edi==0 && cpu.ecx==0 && cpu.eax==0x8000);
}
'''.replace('CODE','\n'.join(code))
        with tempfile.TemporaryDirectory(prefix='nfs-glide3-overlap-') as temp:
            source,binary = Path(temp)/'test.cpp',Path(temp)/'test'
            source.write_text(text)
            subprocess.run([os.environ.get('CXX','clang++'),'-std=c++17','-Wall','-Wextra','-Werror',
                '-I'+str(ROOT/'include'),str(source),'-o',str(binary)],check=True)
            subprocess.run([str(binary)],check=True)

    def test_local_pinned_layout_and_loader(self):
        path = ROOT/'local/resource-audit-egqtxajs/patch-files/drivers/nglide/voodoo2a.dll'
        if not path.exists():
            self.skipTest('Local proprietary reference not supplied')
        before = path.read_bytes()
        report = inspect(path)
        self.assertEqual(report['version']['ProductVersion'],'1.3.0')
        self.assertEqual(report['relocations'],{'3':1607,'0':7})
        self.assertFalse(report['TLS'])
        self.assertEqual(len(report['exports']),34)
        self.assertEqual(len(report['glide3']),56)
        self.assertEqual(len(report['initializers']),8)
        self.assertEqual(len(report['finalizers']),7)
        names = {x['name']:x for x in report['glide3']}
        self.assertEqual(names['_grTexDownloadMipMapLevelPartial@40']['stackBytes'],40)
        self.assertEqual(names['_grVertexLayout@12']['slotRVA'],'0x127b8')
        self.assertEqual(path.read_bytes(),before)

    def test_local_crt_dispatch_keeps_fatal_slots(self):
        path = ROOT/'local/resource-audit-egqtxajs/patch-files/drivers/nglide/voodoo2a.dll'
        if not path.exists():
            self.skipTest('Local proprietary reference not supplied')
        from modern_crt_evidence import inspect_dispatch
        pe = verify(path)
        try:
            decoder = Cs(CS_ARCH_X86, CS_MODE_32)
            decoder.detail = True
            result = inspect_dispatch(decoder,lambda a,n:pe.get_data(a-0x60000000,n),
                0x60004e5f,[(0x6000448b,0x60004490)])
            self.assertEqual(result['verifiedDirectCalls'][0]['selector'],15)
            self.assertEqual(len([s for s in result['slots'] if 'interrupt' in s]),16)
            self.assertNotIn('interrupt',result['verifiedDirectCalls'][0])
        finally:
            pe.close()

    def test_native_draw_scopes_have_no_callbacks_or_yields(self):
        path=ROOT/'local/resource-audit-egqtxajs/patch-files/drivers/nglide/voodoo2a.dll'
        if not path.exists():self.skipTest('Local proprietary reference not supplied')
        from glide3_draw_scope_reference import inspect
        before=path.read_bytes()
        report=inspect(path)
        self.assertEqual(len(report['scopes']),9)
        for scope in report['scopes']:
            self.assertTrue(scope['noWin32CallsOrGuestCallbacks'])
            self.assertTrue(set(scope['onlyCallSlots']) <= {'0x600114e8','0x600114f8'})
        self.assertEqual(path.read_bytes(),before)


if __name__ == '__main__':
    unittest.main()
