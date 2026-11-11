"""NET-2P exact HOST teardown scope and real paired native completion."""
import json
from pathlib import Path
import re
import subprocess
import sys
import unittest

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'scripts'))
from net2i_profile import SITES, scope_calls

GAME = ROOT / 'build/modern-glide3-game-generation-1080-v1'
PROFILE = ROOT / 'build/net2p-finish7-profile-v2'
FIXTURE = ROOT / 'build/net2p-finish-fixture-production-v2'


class FinishProfile(unittest.TestCase):
    def test_exact_finish_rule_and_no_other_barriers(self):
        text = (ROOT / 'experiments/net1/barrier_admission.h').read_text()
        self.assertEqual(re.findall(r'\{(0x[0-9a-f]+),([0-9]+),([0-9]+),(-?1|0),false,CallKind::Finish\}', text),
                         [('0x4c556e', '120', '7', '-1')])
        self.assertNotIn('kind==CallKind::Finish&&!host', text)
        for site in ['0x4c7ed7', '0x4c7f77']:
            self.assertNotIn(site, text)
        for part in SITES:
            original = (GAME / f'nfs3hp.{part}.cpp').read_text()
            self.assertNotIn('CallKind::Finish', scope_calls(original, part, True, True))
        with self.assertRaises(ValueError): scope_calls((GAME/'nfs3hp.30.cpp').read_text(), 30, True, False, True)
        r = subprocess.run([sys.executable, '-B', str(ROOT/'scripts/prepare-net1-address-profile.py'),
                            '--finish7-admission'], capture_output=True, text=True)
        self.assertNotEqual(r.returncode, 0); self.assertIn('requires --continue-admission', r.stderr)

    def test_reversible_eighteen_scopes_and_native_instructions(self):
        count = 0
        for part in SITES:
            original = (GAME / f'nfs3hp.{part}.cpp').read_text()
            adapted = scope_calls(original, part, True, True, True)
            count += adapted.count('BarrierCallScope net2i_scope')
            self.assertEqual(adapted.count('CallKind::Finish'), 1 if part == 30 else 0)
            stripped = re.sub(r'^    (?:\{ // NET-2I audited callsite[^\n]*|net1::BarrierCallScope[^\n]*|} // NET-2I audited callsite|net1::post(?:Runtime8|Continue|Finish)Checkpoint[^\n]*)\n', '', adapted, flags=re.M)
            self.assertEqual(stripped.removeprefix('#include "guest.h"\n'), original)
        self.assertEqual(count, 18)
        info = json.loads((PROFILE/'evidence.json').read_text())
        self.assertTrue(info['finish7Admission']); self.assertEqual(info['finish7Arguments'], [120, 7])
        self.assertEqual(info['finish7Role'], 'HOST-only'); self.assertEqual(info['finish7Callsite'], '0x4c556e')

    def test_whole_teardown_and_critical_cleanup_match_image(self):
        meta = json.loads((FIXTURE/'evidence.json').read_text())
        self.assertTrue(meta['finishAdmission']); self.assertTrue(meta['commonAdmission'])
        self.assertEqual(meta['binary']['sha256'], '240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6')
        self.assertTrue({'0x4c5560', '0x4eb360', '0x4a6c40'} <= set(meta['functions']))
        text = (FIXTURE/'net2h_fixture.h').read_text(); image = (FIXTURE/'guest-image.bin').read_bytes()
        self.assertEqual(text.count('CallKind::Finish'), 1)
        self.assertEqual(text.count('cpu.esp-=4; Methods::sub_4c5560(app,cpu);'), 2)
        for pc, raw in re.findall(r'// ([0-9a-f]{8})\s+([0-9a-f]+)\s+[+-]', text):
            data = bytes.fromhex(raw); offset = int(pc,16)-0x400000
            self.assertEqual(image[offset:offset+len(data)], data)

    def test_retention_then_original_callback_and_cleanup(self):
        for folder, production in [('net2p-control-pairs-v3', False), ('net2p-production-pairs-v2', True)]:
            directory = ROOT/'local'/folder
            pairs = json.loads((directory/'results.json').read_text()); self.assertEqual(len(pairs), 40)
            self.assertEqual(sum(p['scenario']=='retention7' for p in pairs), 20)
            for pair in pairs:
                for role, side in pair['roles'].items():
                    self.assertEqual(side['code'], 0); records = side['records']
                    self.assertEqual([x['phase'] for x in records if x['event']=='NET2H-COMPLETE'], [7])
                    pc = '0x4a6c8b' if role=='host' else '0x4a6ccd'
                    self.assertEqual([x['phase'] for x in records if x.get('pc')==pc], [7])
                    self.assertEqual([(x['pc'],x['inputEnabled']) for x in records if x['event']=='NET2H-TEARDOWN'],
                                     [('0x4c5573',1),('0x4c559d',0)])
                    t = next(x for x in records if x['event']=='NET2H-TRANSPORT')
                    self.assertEqual((t['tx'],t['rx'],t['consumed'],t['queued']), (6,6,6,0))
                    passed = next(x for x in records if x['event']=='NET2H-PASS')
                    self.assertTrue(passed['nativeClockUnchanged'])
                    self.assertEqual(passed['callbacks'],1)
                    if role=='client': self.assertEqual(passed['pairHandoffs'],0)
                    else:
                        self.assertGreater(passed['pairHandoffs'],0)
                        if pair['scenario']=='retention7':
                            b = next(x for x in records if x['event']=='NET2H-BLOCKED')
                            self.assertEqual((b['phase'],b['queued'],b['depth']), (7,6,1))
                            self.assertGreaterEqual(b['pendingWithBytes'],512)
                    if production:
                        file = directory/f"{pair['scenario']}-{pair['iteration']}-{role}.log"
                        d = json.loads(next(x for x in file.read_text().splitlines() if x.startswith('NET2I-POLICY ')).split(' ',1)[1])
                        self.assertEqual(d['schema'],4)
                        self.assertEqual(d['hostFinish7']['nativeReturns'], 1 if role=='host' else 0)
                        self.assertEqual(d['hostFinish7']['handoffs'], passed['handoffs'])
                        # One teardown invocation, unlike Continue's two
                        # invocations and their repeated guard sweeps.
                        if role=='host': self.assertGreaterEqual(passed['guards'],40)
                        for site in d['sites']:
                            if site['handoffs']: self.assertEqual(site['callsite'],0x4c556e)


if __name__ == '__main__': unittest.main()
