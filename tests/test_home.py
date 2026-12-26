import asyncio
import tempfile
import unittest
import os
from pathlib import Path
from unittest.mock import patch
from launcher.home import game_menu, quick_config
from launcher.modes import to_classic_spec
from launcher.home_room import EngineRoom, room_rules


class QuickPlay(unittest.TestCase):
    def test_four_presets_with_seed_and_solo_scaling(self):
        for mode, campaign in [('allstar','classic'), ('adventure','adventure'),
                               ('roguelike','roguelike'), ('bossrush','bossrush')]:
            cfg = quick_config("solo", mode, 7, "easy", "wave")
            spec = to_classic_spec(dict(cfg, seed="33811"), play_kind="solo")
            self.assertEqual(spec.split("-")[9], campaign)
            self.assertTrue(spec.endswith("-outnumbered"))
            self.assertTrue(cfg["walk"])

    def test_advanced_rules(self):
        for kind, style in (("solo", "duel"), ("couch", "team")):
            cfg = quick_config(kind, "allstar", 13, "normal", style, "4123")
            self.assertEqual([cfg[k] for k in ("items", "friendly_fire", "launch", "special")],
                             ["classic", False, "spicy", "mixed"])
            self.assertIn("Team Attack Off    /    1.25x", room_rules(cfg))
            to_classic_spec(dict(cfg, seed="33811"), play_kind=kind)
        for bad in ("-123", "002", "0150", "10000"):
            with self.assertRaises(ValueError):
                quick_config("solo", "allstar", 7, "easy", "duel", bad)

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
    async def test_room_retry_publishes_before_acknowledging(self):
        with tempfile.TemporaryDirectory() as folder:
            root = Path(folder)
            command = root / "command"
            bridge = EngineRoom()
            seen = []

            async def handle(args):
                seen.append((args, command.exists()))
                raise ValueError("Invalid room")

            async def acknowledged():
                while command.exists():
                    await asyncio.sleep(.01)

            bridge.handle = handle
            task = asyncio.create_task(bridge.watch(root))
            try:
                for code in ("AB12", "CD34"):
                    command.write_text("join " + code)
                    await asyncio.wait_for(acknowledged(), 2)
                    self.assertEqual((root / "status").read_bytes(), b"closed")
                self.assertEqual(seen, [(["join", "AB12"], True), (["join", "CD34"], True)])
            finally:
                task.cancel()
                await asyncio.gather(task, return_exceptions=True)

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
