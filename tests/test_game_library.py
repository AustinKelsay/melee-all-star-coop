from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from launcher import modes
from launcher.config import load_prefs, save_prefs
from launcher.game_library import GameLibrary


class LibraryTest(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.path = Path(temp.name)/"prefs.json"
        self.prefs = load_prefs(self.path)
        self.lib = GameLibrary(self)

    def _save_prefs(self, **changes):
        self.prefs = save_prefs({**self.prefs, **changes}, self.path)

    def press(self, keys):
        for key in keys.split():
            self.lib.step(key)

    def test_branching_history_replays_locally_without_inventing_a_practice_path(self):
        self.lib.history = [dict(config=modes.default_config("roguelike"), mode="solo", wins=1, length=13)]
        self.lib.go("history")
        self.press("a")
        self.assertEqual([name for name, value in self.lib.rows()], ["Replay Seed", "Back to Runs"])
        self.assertEqual(self.lib.step("a"), "play")
        self.assertEqual(self.lib.selection[1]["practice_fight"], 0)
        self.assertEqual(self.lib.selection[0], "solo")
        self.press("b")
        self.assertEqual(self.lib.step("b"), "career")

    def test_presets_and_favorites(self):
        self.press("down a down a")
        self.assertEqual(self.lib.cfg, modes.boss_rush())
        self.press("b down down a a a")
        self.assertEqual(load_prefs(self.path)["favorites"][0]["config"], self.lib.cfg)
        self.press("a up a b")
        self.assertTrue(load_prefs(self.path)["favorites"][0])

    def test_code(self):
        self.press("down down down a a")
        code = modes.encode_run_code(modes.launch_party())
        self.lib.step("paste "+code[:-3])
        self.press("start")
        self.assertEqual(self.lib.page, "entry")
        self.lib.step("paste "+code)
        self.press("start")
        self.assertEqual(self.lib.cfg, modes.decode_run_code(code))
        self.assertIsNone(self.lib.selection)
        self.press("a")
        self.assertEqual(self.lib.selection, ("solo", self.lib.cfg))

    def test_true_solo_code_restores_solo_after_couch_setup(self):
        self.press("a down a right b b down down down a a")
        self.assertEqual(self.lib.kind, "couch")
        self.lib.step("paste "+modes.encode_run_code(modes.launch_party()))
        self.press("start")
        self.assertEqual(self.lib.kind, "solo")

    def test_all_controller_pages(self):
        for page in ("team", "rules", "twists", "settings"):
            self.lib.go(page)
            for _ in range(len(self.lib.rows())):
                self.press("right left down")
                panel = self.lib.panel(None, True)
                self.assertEqual(len(panel.splitlines()), 19)
                self.assertLess(int(panel.splitlines()[0].split()[2]), 5)

    def test_setting(self):
        self.press("up a down right")
        self.assertEqual(load_prefs(self.path)["volume"], 40)
