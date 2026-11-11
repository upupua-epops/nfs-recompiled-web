"""Exact summary33 opt-in, native byte audits and real paired exchange evidence."""
from pathlib import Path
import json,re,sys,unittest
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'scripts'))
from net2i_profile import summary_calls

class SummaryExit(unittest.TestCase):
    def test_exact_host_scope_and_original_instructions(self):
        header=(ROOT/'experiments/net1/barrier_admission.h').read_text()
        self.assertEqual(re.findall(r'\{[^\n]+CallKind::Summary33\}',header),['{0x44e4f4,40,33,1,false,CallKind::Summary33}'])
        original=(ROOT/'build/modern-glide3-game-generation-1080-v1/nfs3hp.15.cpp').read_text()
        adapted=summary_calls(original)
        self.assertEqual(adapted.count('BarrierCallScope net2i_scope'),1)
        self.assertNotIn('0x4415d1',adapted)
        stripped=re.sub(r'^    (?:\{ // NET-2I audited callsite[^\n]*|net1::BarrierCallScope[^\n]*|} // NET-2I audited callsite|net1::barriers::summaryCheckpoint[^\n]*)\n','',adapted,flags=re.M)
        self.assertEqual(stripped.removeprefix('#include "guest.h"\n'),original)
        with self.assertRaises(ValueError):summary_calls(adapted)

    def test_native_context_and_profile_are_explicit(self):
        meta=json.loads((ROOT/'build/net2s-summary-fixture-v1/evidence.json').read_text())
        self.assertTrue(meta['summary33Barrier'])
        self.assertEqual([(r['role'],r['callsite'],r['phase']) for r in meta['calls']],[('host','0x44e4f4',33),('client','0x4415d1',33)])
        image=(ROOT/'build/net2s-summary-fixture-v1/guest-image.bin').read_bytes()
        self.assertEqual(image[0x44e4ea-0x400000:0x44e4f9-0x400000],bytes.fromhex('ba21000000b828000000e817850500'))
        profile=json.loads((ROOT/'build/net2s-summary33-profile-v1/evidence.json').read_text())
        self.assertEqual((profile['summary33Role'],profile['summary33Arguments']),('HOST-only',[40,33]))

    def test_old_policy_stops_after_real_client_reply(self):
        cases=json.loads((ROOT/'local/net2s-implementation-v1/old-policy-pairs/results.json').read_text())
        self.assertEqual(len(cases),20)
        for c in cases:
            self.assertTrue(c['expectedBlocked'])
            self.assertEqual([(w['role'],w['phase']) for w in c['wire']],[('host',33),('client',33)])
            r=next(r for r in c['roles']['host']['records'] if r['event']=='NET2H-BLOCKED')
            self.assertEqual((r['pc'],r['queued'],r['consumed'],r['depth']),('0x4a6ab0',6,0,1))
            self.assertGreaterEqual(r['pendingWithBytes'],512)
            self.assertTrue(any(r['event']=='NET2H-COMPLETE' for r in c['roles']['client']['records']))

    def test_new_policy_completes_original_request_reply_ack(self):
        directory=ROOT/'local/net2s-implementation-v1/candidate-pairs'
        cases=json.loads((directory/'results.json').read_text());self.assertEqual(len(cases),40)
        for c in cases:
            for role,side in c['roles'].items():
                r=side['records'];self.assertEqual(side['code'],0)
                self.assertEqual([x['phase'] for x in r if x['event']=='NET2H-COMPLETE'],[33])
                t=next(x for x in r if x['event']=='NET2H-TRANSPORT')
                self.assertEqual((t['tx'],t['rx'],t['consumed'],t['queued']),(6,6,6,0))
                passed=next(x for x in r if x['event']=='NET2H-PASS');self.assertTrue(passed['nativeClockUnchanged'])
                if role=='client':self.assertEqual(passed['handoffs'],0)
                text=(directory/f"{c['scenario']}-{c['iteration']}-{role}.log").read_text()
                p=json.loads(next(l for l in text.splitlines() if l.startswith('NET2I-POLICY ')).split(' ',1)[1])
                self.assertEqual(p['waitOutcomes']['ackConsumed'],int(role=='host'))
                self.assertEqual(p['waitOutcomes']['timeoutBranches'],0)
                self.assertEqual(next(x['count'] for x in p['callbacks'] if x['phase']==33),1)
                self.assertEqual(p['hostSummary33']['nativeReturns'],int(role=='host'))

if __name__=='__main__':unittest.main()
