"""Static validation for The Last Heart Player Guide (docs/guide/guide.html)."""
import unittest

import build_guide


class GuideTests(unittest.TestCase):
    def test_guide_assets_and_pages(self):
        self.assertEqual(build_guide.missing_assets(), [])
        self.assertEqual(build_guide.html_page_count(), 12)
        self.assertGreaterEqual(len(build_guide.asset_refs()), 40)


if __name__ == "__main__":
    unittest.main()
