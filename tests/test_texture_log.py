import importlib.util
from pathlib import Path
import unittest

spec=importlib.util.spec_from_file_location('texture_log',Path(__file__).resolve().parents[1]/'scripts/analyze-texture-log.py')
module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)


class TextureLogTest(unittest.TestCase):
    def test_region_intersection_not_pending_count(self):
        self.assertFalse(module.overlaps((1280,1792,256),(1024,1792,256)))
        self.assertTrue(module.overlaps((1280,1792,256),(1408,1920,128)))
        self.assertTrue(module.overlaps((1280,1792,256),(1280,1792,256)))
        self.assertFalse(module.overlaps((0,0,1),(1,1,1)))

    def test_actual_disjoint_loading_pattern(self):
        text='\n'.join(f'T [texture upload] renderer=1 epoch={i+2} address={hex((i+1)*4)} tile={x},1792 size=256 queuedVertices={i*6} replaced=0'
            for i,x in enumerate([1536,1280,1024,768,512,256,0]))
        result=module.analyze(text)
        self.assertTrue(any(r['pendingVertices'] for r in result['uploads']))
        self.assertTrue(all(not r['knownOtherTileIntersections'] for r in result['uploads']))

    def test_overlap_is_distinct_from_replacement(self):
        result=module.analyze('T [texture upload] renderer=1 epoch=1 address=0x4 tile=0,0 size=256 queuedVertices=0 replaced=0\n'
            'T [texture upload] renderer=1 epoch=2 address=0x8 tile=128,128 size=64 queuedVertices=6 replaced=0')
        self.assertEqual(result['uploads'][-1]['knownOtherTileIntersections'],['0x4'])
        self.assertIn('Known logged rectangles only',result['limits'])
