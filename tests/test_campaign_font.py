"""The menu atlas has to survive HD rendering and small software windows."""
import unittest
from arena import glyphs


class CampaignFont(unittest.TestCase):
    def test_font_is_sharp_and_cells_do_not_bleed(self):
        widths, levels = glyphs.rasterize()
        self.assertEqual(len(widths), 95)
        self.assertGreaterEqual(widths[ord("W")-32], 75)
        self.assertEqual([len(layer) for layer in levels], [1024**2, 512**2, 256**2])
        for level, alpha in enumerate(levels):
            stride = 1024 >> level
            step = 100 >> level
            for k in range(95):
                x, y = k % 10 * step, k // 10 * step
                box = [alpha[r*stride+x:r*stride+x+step] for r in range(y,y+step)]
                self.assertFalse(any(box[0]+box[-1]))
                self.assertFalse(any(row[0] or row[-1] for row in box))
                self.assertEqual(any(map(any,box)), k != 0)
            # Background polygons sample this opaque swatch.
            self.assertEqual(alpha[int(.97*stride)*stride+stride//2],255)
