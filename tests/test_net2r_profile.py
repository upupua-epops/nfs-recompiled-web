"""NET-2R actual-policy paired evidence and unchanged admission safety guards."""
import json
from pathlib import Path
import re
import subprocess
import sys
import unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
from net2i_profile import pending_hooks

class ClientTeardown(unittest.TestCase):
    def test_guard_body_and_only_finish_role_extension(self):
        old=subprocess.check_output(['git','show','101ad037:experiments/net1/barrier_admission.h'],cwd=ROOT,text=True)
        new=(ROOT/'experiments/net1/barrier_admission.h').read_text()
        body=lambda s:s.split('inline bool admit(',1)[1].split(' ++handoffs;',1)[0]
        self.assertEqual(body(old),body(new))
        rules=lambda s:re.findall(r'\{0x[^\n]+CallKind::[^\n]+\}',s)
        current=[r for r in rules(new) if 'Summary33' not in r and 'EarlyQuit32' not in r]
        self.assertEqual(rules(old)[:-1],current[:-1])
        self.assertEqual(current[-1],'{0x4c556e,120,7,-1,false,CallKind::Finish}')
        self.assertIn('ackCPU==&cpu&&ackFrame==cpu.ebp',new)
        adapted=pending_hooks((ROOT/'build/modern-glide3-game-generation-1080-v1/nfs3hp.27.cpp').read_text())
        self.assertEqual(re.findall(r'barrierAdmission\(app,cpu,(0x[0-9a-f]+)\)',adapted),['0x4a6ab0','0x4a6b87'])
        for pc in ['4a6a10','4a6b60','4a6b13','4a6af9','4a6bd5']:
            self.assertIn('barrierCheckpoint(app,cpu,0x'+pc+')',adapted)

    def test_real_old_policy_retains_client(self):
        pairs=json.loads((ROOT/'local/net2r-implementation-v1/old-policy-pairs-v2/results.json').read_text())
        self.assertEqual(len(pairs),20)
        for pair in pairs:
            self.assertTrue(pair['expectedBlocked'])
            records=pair['roles']['client']['records']
            blocked=next(r for r in records if r['event']=='NET2H-BLOCKED')
            self.assertEqual((blocked['pc'],blocked['queued'],blocked['consumed'],blocked['depth']),('0x4a6b87',6,0,1))
            self.assertGreaterEqual(blocked['pendingWithBytes'],512)
            self.assertEqual([(w['role'],w['phase']) for w in pair['wire']],[('host',7)])
            self.assertFalse(any(r['event']=='NET2H-COMPLETE' for r in records))

    def test_original_callback_ack_and_teardown_both_orders(self):
        folder=ROOT/'local/net2r-implementation-v1/candidate-pairs-v3'
        pairs=json.loads((folder/'results.json').read_text());self.assertEqual(len(pairs),40)
        self.assertEqual(sum(p['scenario']=='inverse7' for p in pairs),20)
        for pair in pairs:
            for role,side in pair['roles'].items():
                records=side['records'];self.assertEqual(side['code'],0)
                self.assertEqual([r['phase'] for r in records if r['event']=='NET2H-COMPLETE'],[7])
                t=next(r for r in records if r['event']=='NET2H-TRANSPORT')
                self.assertEqual((t['tx'],t['rx'],t['consumed'],t['queued']),(6,6,6,0))
                text=(folder/f"{pair['scenario']}-{pair['iteration']}-{role}.log").read_text()
                policy=json.loads(next(l for l in text.splitlines() if l.startswith('NET2I-POLICY ')).split(' ',1)[1])
                self.assertEqual(policy['waitOutcomes']['ackConsumed'],int(role=='host'))
                self.assertEqual(policy['waitOutcomes']['timeoutBranches'],0)
                self.assertEqual(policy['waitOutcomes']['inactivePeerBranches'],0)
                self.assertEqual(next(x['count'] for x in policy['callbacks'] if x['phase']==7),1)
                own=policy['hostFinish7' if role=='host' else 'clientFinish7']
                self.assertEqual(own['nativeReturns'],1)
                passed=next(r for r in records if r['event']=='NET2H-PASS')
                self.assertTrue(passed['nativeClockUnchanged'])
                if role=='client':self.assertEqual(passed['pairHandoffs']>0,pair['scenario']=='inverse7')
                self.assertEqual([(r['pc'],r['inputEnabled']) for r in records if r['event']=='NET2H-TEARDOWN'],[('0x4c5573',1),('0x4c559d',0)])

if __name__=='__main__':unittest.main()
