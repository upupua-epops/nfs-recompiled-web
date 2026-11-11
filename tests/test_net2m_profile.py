"""NET-2M opt-in Continue contract, native bytes and actual paired callbacks."""
from pathlib import Path
import importlib.util
import json
import re
import subprocess
import sys
import unittest

ROOT=Path(__file__).resolve().parents[1]
GAME=ROOT/'build/modern-glide3-game-generation-1080-v1'
PROFILE=ROOT/'build/net2m-continue-profile-v1'
FIXTURE=ROOT/'build/net2m-continue-fixture-v1'
RESULTS=ROOT/'local/net2m-paired-final-v1'
spec=importlib.util.spec_from_file_location('net2m_scopes',ROOT/'scripts/net2i_profile.py')
scopes=importlib.util.module_from_spec(spec);spec.loader.exec_module(scopes)


class ContinueProfile(unittest.TestCase):
    def test_exact_four_sites_and_original_instructions(self):
        self.assertEqual(scopes.CONTINUE_SITES,[0x4c588d,0x4c59f0,0x4c58af,0x4c5a0c])
        total=0
        for part in scopes.SITES:
            original=(GAME/f'nfs3hp.{part}.cpp').read_text()
            adapted=scopes.scope_calls(original,part,True,True)
            total+=adapted.count('BarrierCallScope net2i_scope')
            self.assertEqual(adapted.count('CallKind::Continue'),4 if part==30 else 0)
            stripped=re.sub(r'^    (?:\{ // NET-2I audited callsite[^\n]*|net1::BarrierCallScope[^\n]*|} // NET-2I audited callsite|net1::post(?:Runtime8|Continue)Checkpoint[^\n]*)\n','',adapted,flags=re.M)
            self.assertEqual(stripped.removeprefix('#include "guest.h"\n'),original)
        self.assertEqual(total,17)

    def test_no_implicit_activation_or_other_calls(self):
        original=(GAME/'nfs3hp.30.cpp').read_text()
        for runtime in [False,True]:
            self.assertNotIn('CallKind::Continue',scopes.scope_calls(original,30,runtime))
        with self.assertRaises(ValueError):scopes.scope_calls(original,30,False,True)
        header=(ROOT/'experiments/net1/barrier_admission.h').read_text()
        rows=re.findall(r'\{(0x[0-9a-f]+),20,([19]),([01]),false,CallKind::Continue\}',header)
        self.assertEqual(rows,[('0x4c588d','9','1'),('0x4c59f0','9','0'),('0x4c58af','1','1'),('0x4c5a0c','1','0')])
        self.assertIn('kind==rule->kind',header)
        for args in [['--continue-admission'],['--continue-admission','--runtime8-admission']]:
            r=subprocess.run([sys.executable,'-B',str(ROOT/'scripts/prepare-net1-address-profile.py'),*args],capture_output=True,text=True)
            self.assertNotEqual(r.returncode,0);self.assertIn('requires',r.stderr)

    def test_profile_and_original_callback_fixture(self):
        info=json.loads((PROFILE/'evidence.json').read_text())
        self.assertTrue(info['commonBarrierAdmission'] and info['runtime8Admission'] and info['continueAdmission'])
        self.assertEqual(info['continueCallsites'],[hex(x) for x in scopes.CONTINUE_SITES])
        self.assertEqual(info['continueArguments'],[[20,9],[20,1]])
        body='\n'.join(p.read_text() for p in PROFILE.glob('*.cpp'))
        self.assertEqual(body.count('barrierAdmission('),2)
        self.assertEqual(body.count('postContinueCheckpoint('),3)
        self.assertNotRegex(body,r'net1::(?:phase1Admission|hostAck15Admission)\(')
        meta=json.loads((FIXTURE/'evidence.json').read_text())
        self.assertTrue(meta['commonAdmission'] and meta['continueAdmission'])
        self.assertEqual(meta['binary']['sha256'],'240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
        self.assertEqual(meta['originalType4Callback'],'0x4a6c40')
        text=(FIXTURE/'net2h_fixture.h').read_text();image=(FIXTURE/'guest-image.bin').read_bytes()
        self.assertEqual(text.count('CallKind::Continue'),4)
        for pc,raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[+-]',text):
            raw=bytes.fromhex(raw);at=int(pc,16)-0x400000;self.assertEqual(image[at:at+len(raw)],raw)

    def test_real_policy_pairs_and_no_ack_synthesis(self):
        pairs=json.loads((RESULTS/'results.json').read_text());self.assertEqual(len(pairs),40)
        self.assertEqual(sum(p['scenario']=='retention9' for p in pairs),20)
        for pair in pairs:
            for role,side in pair['roles'].items():
                self.assertEqual(side['code'],0);records=side['records']
                self.assertEqual([r['phase'] for r in records if r['event']=='NET2H-COMPLETE'],[9,1])
                pc='0x4a6c8b' if role=='host' else '0x4a6ccd'
                self.assertEqual([r['phase'] for r in records if r.get('pc')==pc],[9,1])
                t=next(r for r in records if r['event']=='NET2H-TRANSPORT')
                self.assertEqual((t['tx'],t['rx'],t['consumed'],t['queued']),(12,12,12,0))
                p=next(r for r in records if r['event']=='NET2H-PASS')
                self.assertGreaterEqual(p['guards'],60);self.assertGreater(p['pairHandoffs'],0)
                self.assertTrue(p['nativeClockUnchanged'])
                text=(RESULTS/f"{pair['scenario']}-{pair['iteration']}-{role}.log").read_text()
                diagnostic=json.loads(next(x for x in text.splitlines() if x.startswith('NET2I-POLICY ')).split(' ',1)[1])
                self.assertEqual(diagnostic['schema'],3)
                self.assertEqual([(r['phase'],r['nativeReturns']) for r in diagnostic['continue']],[(9,1),(1,1)])
                allowed={0x4c588d,0x4c58af} if role=='host' else {0x4c59f0,0x4c5a0c}
                for r in diagnostic['sites']:
                    if r['handoffs']:self.assertIn(r['callsite'],allowed)
                if pair['scenario']=='retention9':
                    b=next(r for r in records if r['event']=='NET2H-BLOCKED')
                    self.assertEqual((b['phase'],b['queued'],b['depth']),(9,6,1) if role=='host' else (1,6,1))


if __name__=='__main__':unittest.main()
