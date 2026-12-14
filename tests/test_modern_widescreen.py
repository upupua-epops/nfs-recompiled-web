"""Pure mathematical invariants of the inspected native Full/Centered path."""
import sys
from pathlib import Path
import unittest

sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'scripts'))
from modern_widescreen_evidence import full_centered_projection


class WidescreenProjection(unittest.TestCase):
    def test_auto_preserves_vertical_and_pixel_geometry(self):
        base=full_centered_projection(640,480)
        hd=full_centered_projection(800,600)
        wide=full_centered_projection(856,480)
        self.assertAlmostEqual(base['autoHorizontalDegrees'],90)
        self.assertAlmostEqual(wide['autoHorizontalDegrees'],106.4317488302062)
        self.assertEqual(wide['virtual'],[0,-81,856,642])
        self.assertEqual(wide['clip'],[0,0,856,480])
        self.assertEqual(wide['center'],[428,240])
        for sample in [base,hd,wide]:
            self.assertAlmostEqual(sample['focal'][0],sample['focal'][1])
            self.assertAlmostEqual(sample['visibleVerticalDegrees'],base['visibleVerticalDegrees'])
        self.assertAlmostEqual(wide['focal'][0],320)
        # A lateral ray rejected by the 4:3 clip lies inside the wide clip.
        ray=1.2
        self.assertGreater(base['center'][0]+ray*base['focal'][0],base['width'])
        self.assertLess(wide['center'][0]+ray*wide['focal'][0],wide['width'])
        self.assertAlmostEqual(wide['normalizedHudXScale']*856,640)
        self.assertEqual(wide['uiRect'],[108,0,640,480])

    def test_fixed_angle_does_not_promise_same_vertical_coverage(self):
        base=full_centered_projection(640,480,horizontal=90)
        wide=full_centered_projection(856,480,horizontal=90)
        self.assertAlmostEqual(wide['focal'][0],wide['focal'][1])
        self.assertLess(wide['visibleVerticalDegrees'],base['visibleVerticalDegrees'])
        self.assertEqual(wide['selectedHorizontalDegrees'],90)

    def test_exact_16_9_720_preserves_geometry_and_vertical(self):
        base=full_centered_projection(640,480)
        near=full_centered_projection(856,480)
        hd=full_centered_projection(1280,720)
        self.assertAlmostEqual(hd['aspect'],16/9)
        self.assertEqual(hd['virtual'],[0,-120,1280,960])
        self.assertEqual(hd['clip'],[0,0,1280,720])
        self.assertEqual(hd['uiRect'],[160,0,960,720])
        self.assertAlmostEqual(hd['focal'][0],480)
        self.assertAlmostEqual(hd['focal'][1],480)
        self.assertAlmostEqual(hd['visibleVerticalDegrees'],base['visibleVerticalDegrees'])
        self.assertGreater(hd['autoHorizontalDegrees'],base['autoHorizontalDegrees'])
        self.assertLess(hd['autoHorizontalDegrees'],near['autoHorizontalDegrees'])
        self.assertAlmostEqual(hd['autoHorizontalDegrees'],106.26020470831196)
        self.assertAlmostEqual(hd['normalizedHudXScale'],.75)

    def test_invalid_parameters(self):
        for width,height in [(0,480),(856,0),(-1,480)]:
            with self.assertRaises(ValueError):full_centered_projection(width,height)
        with self.assertRaises(ValueError):full_centered_projection(856,480,180)

    def test_full_hd_reuses_native_720_aspect_and_hud(self):
        hd=full_centered_projection(1280,720)
        full=full_centered_projection(1920,1080)
        self.assertEqual(full['virtual'],[0,-180,1920,1440])
        self.assertEqual(full['clip'],[0,0,1920,1080])
        self.assertEqual(full['uiRect'],[240,0,1440,1080])
        self.assertEqual(full['center'],[960,540])
        for key in ('aspect','autoHorizontalDegrees','visibleVerticalDegrees','normalizedHudXScale'):
            self.assertAlmostEqual(full[key],hd[key])
        for value in full['focal']:self.assertAlmostEqual(value,720)

    def test_qhd_and_uhd_keep_full_hd_projection_and_hud(self):
        full=full_centered_projection(1920,1080)
        for width,height in ((2560,1440),(3840,2160)):
            with self.subTest(width=width,height=height):
                mode=full_centered_projection(width,height)
                self.assertEqual(mode['virtual'],[0,-height//6,width,height*4//3])
                self.assertEqual(mode['clip'],[0,0,width,height])
                self.assertEqual(mode['uiRect'],[width//8,0,width*3//4,height])
                self.assertEqual(mode['center'],[width//2,height//2])
                for key in ('aspect','autoHorizontalDegrees','visibleVerticalDegrees','normalizedHudXScale'):
                    self.assertAlmostEqual(mode[key],full[key])
                for value in mode['focal']:
                    self.assertAlmostEqual(value,height*2/3)


if __name__=='__main__':unittest.main()
