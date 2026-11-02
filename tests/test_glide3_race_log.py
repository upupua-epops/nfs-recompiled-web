"""Asset-free tests for the read-only log analyzer and optional replay-data generator."""
import importlib.util
import json
from pathlib import Path
import subprocess
import shutil
import tempfile
import unittest

ROOT=Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('race_log_analysis',ROOT/'scripts/analyze-glide3-race-log.py')
analysis=importlib.util.module_from_spec(spec);spec.loader.exec_module(analysis)


def witness():
    return ('[race-raster-witness] n=1 native=0x1003480 role=alpha-pass ticks=513 presentation=4 '
      'source=0x20 format=12 textureAlpha=0..255 bounds=0,0,16,16 clip=0,0,640,480 target=1 '
      'depth=1/7 write=0 scale=1 cull=0 rejected=0 combine=0/0 alphaTest=4 ref=0 blend=1,5,4,0 fog=0 vertices=filter=1 clamp=0,0 '
      '[0,0,z=65501,q=0.000667,rgba=1,0,0,1,st=0,0,mappedZ=0.9994]'
      '[16,0,z=65501,q=0.000667,rgba=0,1,0,1,st=0.17,0,mappedZ=0.9994]'
      '[0,16,z=65501,q=0.000667,rgba=0,0,1,1,st=0,0.17,mappedZ=0.9994] CPU command witness')


class RaceLogAnalysis(unittest.TestCase):
    def test_backend_costs_exclude_mixed_config_and_menu_windows(self):
        totals={'validRealSeconds':10,'simulationSeconds':5,'simulationPerReal':.5,'worldUpdates':320}
        clock={'session':1,'ticks':832,'total':totals,'displayedHUDTotal':dict(totals),'window':dict(totals),
               'configurationSequence':3,'graphics':{'carDetail':'High'},'configurationTotal':dict(totals)}
        b={'entireWindowSameActiveConfiguration':True,'windowMs':5000,'raceConfiguration':3,'raceSession':1,
           'counters':{'presents':40,'triangles':800,'glRequests':2000,'glDraw':40,'vertexBytes':96000,'batchFlushes':40},
           'cpuWallMs':{'dispatch':{'total':4000},'contextLease':{'total':2500}}}
        rows=['[race-clock] '+json.dumps(clock),'[glide3-summary] '+json.dumps(b)]
        b['entireWindowSameActiveConfiguration']=False;rows.append('[glide3-summary] '+json.dumps(b))
        r=analysis.analyze('\n'.join(rows));self.assertEqual(r['currentConfiguration']['carDetail'],'High')
        self.assertEqual(r['currentConfigurationTotal']['simulationPerReal'],.5)
        self.assertEqual(len(r['singleConfigurationRaceBackendWindows']),1)
        self.assertEqual(r['singleConfigurationRaceBackendWindows'][0]['presentationRequestsPerSecond'],8)
        self.assertEqual(r['singleConfigurationRaceBackendWindows'][0]['glCallsPerRequestedTriangle'],2.5)
        self.assertEqual(r['singleConfigurationRaceBackendWindows'][0]['timingSchema'],1)
        b['entireWindowSameActiveConfiguration']=True;b['timingSchema']=2
        b['dispatchTimingPolicy']='sampled, raw measured subset only'
        b['cpuWallMs']['dispatch']={'n':800,'sampledCalls':1,'sampleWeight':1024,'sampledDurationMs':.001,'fullyTimedCalls':0,'fullyTimedDurationMs':0}
        newer=analysis.analyze('[race-clock] '+json.dumps(clock)+'\n[glide3-summary] '+json.dumps(b))['singleConfigurationRaceBackendWindows'][0]
        self.assertEqual(newer['timingSchema'],2)
        self.assertEqual(newer['dispatchTimingPolicy'],b['dispatchTimingPolicy'])
        self.assertEqual(newer['nestedWallTimes']['dispatch'],b['cpuWallMs']['dispatch'])
        self.assertNotIn('total',newer['nestedWallTimes']['dispatch'])

    def test_schema4_draw_keeps_explicit_raw_coverage_and_old_schema2(self):
        totals={'validRealSeconds':10,'simulationSeconds':10,'simulationPerReal':1,'worldUpdates':640}
        clock={'session':1,'ticks':1152,'total':totals,'displayedHUDTotal':dict(totals),'window':dict(totals)}
        b={'entireWindowSameActiveConfiguration':True,'windowMs':5000,'raceConfiguration':1,'raceSession':1,
           'counters':{'presents':320,'triangles':800,'glRequests':2000,'glDraw':40,'vertexBytes':96000,'batchFlushes':40},
           'timingSchema':4,'drawSamplingConfigured':True,'drawTimingPolicy':'selected 1/1024, no extrapolation','timingCollection':'independent atomic fields',
           'cpuWallMs':{'draw':{'n':800,'sampledCalls':1,'sampleWeight':1024,'sampledDurationMs':.003,'fullyTimedCalls':0,'fullyTimedDurationMs':0},
                        'dispatch':{'n':1000,'sampledCalls':1,'sampleWeight':1024,'sampledDurationMs':.004}}}
        r=analysis.analyze('[race-clock] '+json.dumps(clock)+'\n[glide3-summary] '+json.dumps(b))['singleConfigurationRaceBackendWindows'][0]
        self.assertEqual(r['timingSchema'],4);self.assertEqual(r['drawTimingPolicy'],b['drawTimingPolicy'])
        self.assertTrue(r['drawSamplingConfigured']);self.assertEqual(r['nestedWallTimes'],b['cpuWallMs'])
        self.assertNotIn('total',r['nestedWallTimes']['draw']);self.assertNotIn('max',r['nestedWallTimes']['draw'])

    def test_summary_units_fresh_and_duplicate_samples(self):
        totals={'validRealSeconds':10,'simulationSeconds':10,'simulationPerReal':1,'worldUpdates':640}
        clock={'session':1,'ticks':1152,'total':totals,'displayedHUDTotal':dict(totals),'window':dict(totals)}
        text='[race-clock] '+json.dumps(clock)+'\n[race-clock-final] '+json.dumps(clock)+' fresh=true\n'+witness()
        result=analysis.analyze(text)
        self.assertTrue(result['fresh']);self.assertEqual(result['updatesPerValidSecond'],64)
        self.assertEqual(len(result['uniqueWindows']),1);self.assertEqual(result['worldErrorSeconds'],0)
        clock['total']['simulationPerReal']=2
        with self.assertRaisesRegex(ValueError,'Inconsistent'):analysis.analyze('[race-clock] '+json.dumps(clock))
        clock['total']['simulationPerReal']=1;clock['total']['validRealSeconds']=float('nan')
        with self.assertRaisesRegex(ValueError,'Invalid valid-race'):analysis.analyze('[race-clock] '+json.dumps(clock))
    def test_witness_shape_and_no_assumed_texture_use(self):
        row=analysis.parse_witness(witness());self.assertEqual(row['fields']['combine'],'0/0')
        self.assertEqual(row['fields']['filter'],'1');self.assertEqual(row['fields']['clamp'],'0,0')
        before=analysis.parse_witness(witness().replace('vertices=filter=1 clamp=0,0 ','filter=1 clamp=0,0 vertices='))
        self.assertEqual(row,before)
        legacy=analysis.parse_witness(witness().replace('filter=1 clamp=0,0 ',''))
        self.assertNotIn('filter',legacy['fields']);self.assertNotIn('clamp',legacy['fields'])
        self.assertEqual(row['fields']['format'],'12');self.assertEqual(row['vertices'][0][3],.000667)
        with self.assertRaisesRegex(ValueError,'Nonfinite'):analysis.parse_witness(witness().replace('q=0.000667','q=nan',1))
        with self.assertRaisesRegex(ValueError,'Incomplete'):analysis.parse_witness(witness().replace(' depth=1/7',''))
    def test_fixture_is_compilable_data_and_rejects_other_contracts(self):
        row=analysis.parse_witness(witness());result={'witnesses':[row]}
        generated=analysis.sky_fixture(result);self.assertIn('recordedSky',generated)
        compiler=shutil.which('c++')
        if compiler:
            with tempfile.TemporaryDirectory() as tmp:
                source=Path(tmp)/'probe.cpp';binary=Path(tmp)/'probe'
                source.write_text('#include "'+str(ROOT/'experiments/modern-glide3/draw_contract.h')+'"\n'+generated+'\nint main(){return recordedSky[0].expected[3]==255?0:1;}\n')
                subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(source),'-o',str(binary)],check=True,capture_output=True)
                subprocess.run([str(binary)],check=True,capture_output=True)
        row['fields']['depth']='2/3'
        with self.assertRaisesRegex(ValueError,'contract differs'):analysis.sky_fixture(result)
