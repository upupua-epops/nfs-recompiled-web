import importlib.util
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest
ROOT=Path(__file__).resolve().parents[1]
class FrameCaptureTests(unittest.TestCase):
    def test_dynamic_selection_and_control_without_browser(self):
        node=shutil.which('node')
        if not node:self.skipTest('Existing Node unavailable')
        result=subprocess.run([node,'tests/glide3_frame_capture.cjs'],cwd=ROOT,check=True,capture_output=True,text=True)
        self.assertIn('FRAME-CAPTURE-CPU-PASS',result.stdout)
    def test_packet_abi_and_rejection_bound(self):
        compiler=shutil.which('c++')
        if not compiler:self.skipTest('Existing C++ compiler unavailable')
        with tempfile.TemporaryDirectory() as tmp:
            output=Path(tmp)/'packet'
            subprocess.run([compiler,'-std=c++17','-Wall','-Wextra','-Werror',str(ROOT/'tests/glide3_frame_capture.cpp'),'-o',str(output)],check=True,capture_output=True)
            result=subprocess.run([str(output)],check=True,capture_output=True,text=True)
            self.assertIn('FRAME-CAPTURE-PACKET-PASS',result.stdout)
    def test_evidence_classification_does_not_confuse_alpha_depth_and_overwrite(self):
        spec=importlib.util.spec_from_file_location('frame_analysis',ROOT/'scripts/analyze-glide3-frame-capture.py')
        module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
        state={'scissor':[0,0,100,100],'scissorEnabled':False,'colorMask':[True]*4}
        event={'index':0,'kind':'draw','state':state,'samples':{'0':{'before':[100,120,160,255],'after':[0,0,0,255],'sourceRGBA8':[0,0,0,255]}},'tests':{'0':{'rasterWithoutScissor':True,'alphaWithoutDepthOrScissor':True,'alphaAndDepthWithoutScissor':True}}}
        capture={'status':'done','complete':True,'width':100,'height':100,'canvasSize':[100,100],'selection':{'points':[{'x':50,'y':30}]},'events':[event]}
        result=module.inspect(capture);self.assertEqual(result['points'][0]['firstBlackOverwriteEvent'],0)
        event['samples']['0']['before']=[0,0,0,255];event['tests']['0']['alphaWithoutDepthOrScissor']=False
        result=module.inspect(capture);self.assertIn('Fragment discard',result['points'][0]['timeline'][0]['observation']);self.assertIsNone(result['points'][0]['firstBlackOverwriteEvent'])
        event['tests']['0']['alphaWithoutDepthOrScissor']=True;event['tests']['0']['alphaAndDepthWithoutScissor']=False
        result=module.inspect(capture);self.assertIn('Depth rejection',result['points'][0]['timeline'][0]['observation'])
        event['tests']['0']={'pending':True};result=module.inspect(capture);self.assertIn('pending',result['points'][0]['timeline'][0]['observation'])
    def test_old_no_candidate_does_not_claim_complete_trace(self):
        spec=importlib.util.spec_from_file_location('frame_analysis',ROOT/'scripts/analyze-glide3-frame-capture.py')
        module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
        result=module.inspect({'version':1,'status':'done','complete':True,'selection':{'points':[]},'events':[]})
        self.assertFalse(result['complete']);self.assertFalse(result['traceRecorded'])
