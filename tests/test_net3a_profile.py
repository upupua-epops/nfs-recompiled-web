"""NET-3A exact original early Quit32 contract and isolated causal evidence."""
import importlib.util,json,re,subprocess,sys,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
sys.path[:0]=[str(ROOT/'scripts'),str(ROOT/'disasm')]
import pefile
from modern_inputs import fingerprint,LAYOUT
spec=importlib.util.spec_from_file_location('net3a_profile',ROOT/'scripts/prepare-net3a-early-quit-profile.py')
adapter=importlib.util.module_from_spec(spec);spec.loader.exec_module(adapter)
EVIDENCE=ROOT/'local/net3a-review-v1'
class EarlyQuit(unittest.TestCase):
    def test_original_callsites_and_branches(self):
        binary=ROOT/'local/resource-audit-egqtxajs/patch-files/nfs3.exe'
        self.assertEqual(fingerprint(binary),LAYOUT['binaries']['nfs3.exe'])
        pe=pefile.PE(str(binary));self.addCleanup(pe.close)
        audit=json.loads((EVIDENCE/'native-audit.json').read_text());checked=set()
        for function in audit['functions'].values():
            text=(ROOT/function['file']).read_text()
            for pc,raw,asm in function['asm']:
                value=bytes.fromhex(raw);self.assertEqual(pe.get_data(int(pc,16)-0x400000,len(value)),value)
                self.assertIn('// '+pc+'  '+raw+' ',text);checked.add(pc)
        self.assertEqual(len(checked),1901)
        self.assertEqual(pe.get_data(0x4c5902-0x400000,15),bytes.fromhex('ba20000000b814000000e8ff10feff'))
        self.assertEqual(pe.get_data(0x4c5564-0x400000,15),bytes.fromhex('ba07000000b878000000e89d14feff'))

    def test_single_guarded_extension(self):
        old=subprocess.check_output(['git','show','81e1041:experiments/net1/barrier_admission.h'],cwd=ROOT,text=True)
        new=(ROOT/'experiments/net1/barrier_admission.h').read_text()
        rules=lambda s:re.findall(r'\{0x[^\n]+CallKind::[^\n]+\}',s)
        self.assertEqual(rules(new),rules(old)+['{0x4c590c,20,32,1,false,CallKind::EarlyQuit32}'])
        guards=lambda s:s.split('inline bool admit(',1)[1].split(' ++handoffs;',1)[0]
        self.assertEqual(guards(old),guards(new))
        self.assertIn('!host||cpu.esi!=4||mode==0||mode==1',new)
        self.assertIn('0x6fd3a0',new)
        self.assertIn('int32_t(U(app->getMemory<U>(0x6fd3a0)))>1',new)

    def test_overlay_is_reversible_and_preserves_other_files(self):
        source=ROOT/'build/net3-automatic-role-profile-v1';profile=ROOT/'build/net3a-early-quit-profile-v1'
        info=adapter.verify(profile);self.assertEqual(info['earlyQuitArguments'],[20,32])
        name='nfs3hp.30.cpp';out=adapter.adapt((source/name).read_text());self.assertEqual(out,(profile/name).read_text())
        restored=re.sub(r'^    \{ // NET-3A early-quit callsite\n    net1::BarrierCallScope net3a_scope[^\n]+\n','',out,flags=re.M)
        restored=restored.replace('\n    } // NET-3A early-quit callsite','')
        restored=re.sub(r'^    net1::barriers::postEarlyQuit[^\n]+\n','',restored,flags=re.M)
        self.assertEqual(restored,(source/name).read_text())
        with self.assertRaises(ValueError):adapter.adapt(out)
        for file in info['files']:
            if file!=name:self.assertEqual((profile/file).read_bytes(),(source/file).read_bytes())

    def test_old_policy_reproduces_upstream_retention(self):
        pairs=json.loads((EVIDENCE/'old-policy-pairs/results.json').read_text());self.assertEqual(len(pairs),20)
        for pair in pairs:
            self.assertTrue(pair['expectedBlocked'])
            self.assertEqual([(w['role'],w['phase']) for w in pair['wire']],[('host',32),('client',32)])
            host=pair['roles']['host']['records'];client=pair['roles']['client']['records']
            blocked=next(r for r in host if r['event']=='NET2H-BLOCKED')
            self.assertEqual((blocked['pc'],blocked['queued'],blocked['consumed'],blocked['depth']),('0x4a6ab0',6,0,1))
            self.assertGreater(blocked['waiting'],0);self.assertGreaterEqual(blocked['pendingWithBytes'],512)
            self.assertFalse(any(r['event']=='NET2H-COMPLETE' for r in host))
            self.assertEqual([r['phase'] for r in client if r['event']=='NET2H-COMPLETE'],[32])
            self.assertTrue(any(r['event']=='NET2H-EARLYWAIT' and r['phase']==7 and r['request']==0 for r in client))

    def test_candidate_completes_original_callbacks_and_teardown(self):
        folder=EVIDENCE/'candidate-pairs';pairs=json.loads((folder/'results.json').read_text());self.assertEqual(len(pairs),40)
        self.assertEqual(sum(p['scenario']=='retention32' for p in pairs),20)
        for pair in pairs:
            for role,side in pair['roles'].items():
                self.assertEqual(side['code'],0);r=side['records']
                self.assertEqual([x['phase'] for x in r if x['event']=='NET2H-COMPLETE'],[32,7])
                self.assertEqual([x['phase'] for x in r if x.get('pc')==('0x4a6c8b' if role=='host' else '0x4a6ccd')],[32,7])
                transport=next(x for x in r if x['event']=='NET2H-TRANSPORT')
                self.assertEqual((transport['tx'],transport['rx'],transport['consumed'],transport['queued']),(12,12,12,0))
                self.assertEqual([(x['pc'],x['inputEnabled']) for x in r if x['event']=='NET2H-TEARDOWN'],[('0x4c5573',1),('0x4c559d',0)])
                passed=next(x for x in r if x['event']=='NET2H-PASS');self.assertTrue(passed['nativeClockUnchanged'])
                text=(folder/f"{pair['scenario']}-{pair['iteration']}-{role}.log").read_text()
                policy=json.loads(next(l for l in text.splitlines() if l.startswith('NET2I-POLICY ')).split(' ',1)[1])
                self.assertEqual(policy['schema'],7);self.assertEqual(policy['hostEarlyQuit32']['nativeReturns'],int(role=='host'))
                self.assertEqual(policy['waitOutcomes']['ackConsumed'],2*int(role=='host'))
                self.assertEqual(policy['waitOutcomes']['timeoutBranches'],0)
                self.assertEqual(policy['waitOutcomes']['inactivePeerBranches'],0)

    def test_pending_frame_hash_attribution(self):
        def fnv(start,data):
            for byte in bytes.fromhex(data):start=((start^byte)*16777619)&0xffffffff
            return start
        self.assertEqual(fnv(305162577,'000404002000'),875916401)
        self.assertEqual(fnv(2453914465,'000404dc2000'),1326527541)

    def test_profile_is_explicit_and_temporary(self):
        cmake=(ROOT/'CMakeLists.txt').read_text();self.assertIn('option(NFS_NET3A_EARLY_QUIT "Isolated audited HOST early Quit32 admission" OFF)',cmake)
        cache=(ROOT/'build/web-net3a-v1/CMakeCache.txt').read_text()
        for value in ['NFS_NET3A_EARLY_QUIT:BOOL=ON','NFS_NET3_AUTOMATIC_ROLE:BOOL=ON','NFS_GLIDE3_PERSISTENT_STORAGE:BOOL=OFF']:
            self.assertIn(value,cache)
if __name__=='__main__':unittest.main()
