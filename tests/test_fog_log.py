"""Independent node-search verifier and complete/missing/corrupt capture behavior."""
import importlib.util
from pathlib import Path
import unittest

p=Path(__file__).resolve().parents[1]/'scripts/analyze-fog-log.py'
spec=importlib.util.spec_from_file_location('fog_log',p);fog_log=importlib.util.module_from_spec(spec);spec.loader.exec_module(fog_log)


class FogLog(unittest.TestCase):
    def test_reported_q_intervals_without_inventing_values(self):
        for q,lo,w in [(.000771214,41,.682214912),(.000771212,41,.682231296),(.000691209,42,.337615872)]:
            result=fog_log.expected(q,None)
            self.assertEqual(result['lo'],lo);self.assertEqual(result['hi'],lo+1)
            self.assertAlmostEqual(result['weight'],w);self.assertIsNone(result['factor'])

    def test_complete_capture_and_off_do_not_reuse_old_fog(self):
        table=list(range(64));h=fog_log.table_hash(table);hexbytes=bytes(table).hex()
        lines=[f'[fog table] renderer=7 hash={h} count=64 hex={hexbytes}']
        for mode in (2,0,2):
            q=fog_log.f32(.000771214);factor=fog_log.expected(q,table)['factor'] if mode==2 else 0.
            lines.append(f'[fog sample] hash={h} mode={mode} loaded=1 q={q:.9g} factorCPU={factor:.9g} factorUniformCPU={factor:.9g}')
        report=fog_log.analyze('\n'.join(lines))
        self.assertEqual(len(report['tables'][h]),64)
        self.assertEqual([r['status'] for r in report['samples']],['verified']*3)
        self.assertEqual(report['samples'][1]['factor'],0)

    def test_missing_truncated_and_corrupt_records(self):
        s='[fog sample] hash=00000000 mode=2 loaded=1 q=.000771214 factorCPU=.1 factorUniformCPU=.1'
        self.assertEqual(fog_log.analyze(s)['samples'][0]['status'],'missing-full-table')
        for line in ('[fog table] hash=00000000 count=64 hex=00',
                     '[fog table] hash=00000000 count=64 hex='+'00'*64):
            with self.assertRaises(ValueError):fog_log.analyze(line)
        table=[255]*64;h=fog_log.table_hash(table)
        with self.assertRaises(ValueError):fog_log.analyze(f'[fog table] hash={h} count=64 hex='+bytes(table).hex()+'\n'+s.replace('00000000',h))

    def test_limits_and_nodes(self):
        table=list(range(64))
        self.assertEqual(fog_log.expected(2,table)['factor'],0)
        self.assertEqual(fog_log.expected(0,table)['factor'],63/255)
        for i in range(64):
            q=(8-i%4)/2**(3+i//4)
            self.assertAlmostEqual(fog_log.expected(q,table)['factor'],i/255)


if __name__=='__main__':unittest.main()
