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

    def test_invalid_parameters(self):
        for width,height in [(0,480),(856,0),(-1,480)]:
            with self.assertRaises(ValueError):full_centered_projection(width,height)
        with self.assertRaises(ValueError):full_centered_projection(856,480,180)


if __name__=='__main__':unittest.main()
