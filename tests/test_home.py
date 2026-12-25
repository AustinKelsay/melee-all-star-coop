import unittest
import os
from pathlib import Path
from unittest.mock import patch
from launcher.home import game_menu, quick_config
from launcher.modes import to_classic_spec


class QuickPlay(unittest.TestCase):
    def test_four_presets_with_seed_and_solo_scaling(self):
        for mode, campaign in [('allstar','classic'), ('adventure','adventure'),
                               ('roguelike','roguelike'), ('bossrush','bossrush')]:
            cfg = quick_config("solo", mode, 7, "easy", "wave")
            spec = to_classic_spec(dict(cfg, seed="33811"), play_kind="solo")
            self.assertEqual(spec.split("-")[9], campaign)
            self.assertTrue(spec.endswith("-outnumbered"))
            self.assertTrue(cfg["walk"])

    def test_simple_defaults_and_doubles(self):
        for kind, style in [('solo','duel'), ('solo','cpu'), ('couch','team')]:
            cfg = quick_config(kind, 'allstar', 13, 'normal', style)
            spec = to_classic_spec(dict(cfg, seed="33811"), play_kind=kind)
            self.assertEqual(spec.endswith("-1v1"), style == 'duel')
            self.assertEqual(cfg["partner_mode"] == 'cpu', style == 'cpu')
            self.assertEqual(cfg["roster"], 'grid' if style=='duel' else 'doubles')
        with self.assertRaises(ValueError):
            quick_config("couch", "allstar", 13, "normal", "duel")

class GameMenu(unittest.IsolatedAsyncioTestCase):
    async def test_return_then_go_online(self):
        requests = iter(["couch allstar 7 hard team", "online"])
        runs = []

        async def seat(parent, *args):
            self.assertEqual(parent, "123")
            if root := os.environ.get("COOP_FRONT_DIR"):
                (Path(root) / "request").write_text(next(requests))
            else:
                runs.append(args)

        with patch("launcher.home.play", seat), self.assertRaises(SystemExit) as result:
            await game_menu("123")
        self.assertNotIn("COOP_FRONT_DIR", os.environ)
        self.assertEqual(result.exception.code, 11)
        self.assertEqual(runs, [("couch", "allstar", "7", "hard", "team")])
