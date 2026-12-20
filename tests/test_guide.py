"""Static validation for The Last Heart Player Guide (docs/guide/guide.html)."""
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import build_guide
import records
from launcher.updater import APP_VERSION


class GuideTests(unittest.TestCase):
    def test_guide_assets_and_pages(self):
        self.assertEqual(build_guide.missing_assets(), [])
        self.assertEqual(build_guide.html_page_count(), 14)
        self.assertGreaterEqual(len(build_guide.asset_refs()), 40)

    def test_release_and_roguelike_reference(self):
        html = build_guide.GUIDE_HTML.read_text(encoding="utf-8")
        self.assertIn(f'<meta name="guide-version" content="{APP_VERSION}">', html)
        self.assertIn(f"The Last Heart v{APP_VERSION}", html)
        full = records._build((1 << len(records.UPGRADES)) - 1)
        for label in full["upgrades"] + full["synergies"]:
            with self.subTest(label=label):
                self.assertIn(label, html)

    def test_true_solo_reference(self):
        html = build_guide.GUIDE_HTML.read_text(encoding="utf-8")
        for label in ("True Solo · Pure 1v1", "None (Solo)", "Enemy Scaling", "Classic Outnumbered",
                      "1v1 → 1v2 → 1v3", "Fighting Spirit", "1P Run Card", "LHRUN.4"):
            with self.subTest(label=label):
                self.assertIn(label, html)

    def test_print_images_keep_transparency_and_fall_back_without_magick(self):
        stage = Path(self.enterContext(tempfile.TemporaryDirectory()))
        (stage / "img").mkdir()
        html = '<img src="img/screen-vs.png"><img src="img/screen-rules.png">'
        for name in ("screen-vs.png", "screen-rules.png"):
            (stage / "img" / name).write_bytes(b"original")

        def convert(cmd, **kwargs):
            if "identify" in cmd:
                opaque = Path(cmd[-1]).name == "screen-vs.png"
                return subprocess.CompletedProcess(cmd, 0, stdout=str(opaque))
            self.assertIn("4:4:4", cmd)
            Path(cmd[-1]).write_bytes(b"jpeg")
            return subprocess.CompletedProcess(cmd, 0)

        with patch("build_guide.shutil.which", return_value=None):
            self.assertEqual(build_guide.optimize_images(stage, html), html)
        with patch("build_guide.shutil.which", return_value="magick"):
            with patch("build_guide.subprocess.run", side_effect=OSError):
                self.assertEqual(build_guide.optimize_images(stage, html), html)
            with patch("build_guide.subprocess.run", side_effect=convert):
                result = build_guide.optimize_images(stage, html)
        self.assertEqual(result, html.replace("screen-vs.png", "screen-vs.print.jpg"))
        self.assertEqual((stage / "img/screen-vs.png").read_bytes(), b"original")
        self.assertEqual((stage / "img/screen-vs.print.jpg").read_bytes(), b"jpeg")


if __name__ == "__main__":
    unittest.main()
