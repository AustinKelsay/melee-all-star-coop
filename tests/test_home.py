import asyncio
import tempfile
import unittest
import os
from pathlib import Path
from unittest.mock import patch
from types import SimpleNamespace
from launcher.continuous import prepare, resolve
from launcher.game_library import GameLibrary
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

class Continuous(unittest.TestCase):
    def test_each_choice_has_its_own_score_file(self):
        with tempfile.TemporaryDirectory() as folder, patch.dict(os.environ, COOP_VIRTUAL="0"):
            root = Path(folder)
            library = GameLibrary(SimpleNamespace(records_root=root, mutual_models=0))
            route = prepare(root, library, "solo allstar 13 normal duel 0000")
            self.assertTrue(route.split()[0].endswith("-1v1"))
            first, = root.glob("arena/*/0/campaign.log")
            self.assertTrue(first.samefile(root/"score"))
            self.assertTrue((first.parents[1]/"career").read_text().endswith(" solo\n"))
            route = prepare(root, library, "couch adventure 7 hard team")
            self.assertIn("-adventure", route)
            self.assertFalse(first.samefile(root/"score"))
            self.assertEqual(len(list(root.glob("arena/*/career"))), 2)

    def test_library_and_practice_keep_their_rules(self):
        with tempfile.TemporaryDirectory() as folder, patch.dict(os.environ, COOP_VIRTUAL="1"):
            root = Path(folder)
            library = GameLibrary(SimpleNamespace(records_root=root, mutual_models=0))
            config = quick_config("solo", "allstar", 7, "easy", "cpu")
            config.update(seed="123", partner=9, partner_level=4, walk=False)
            library.selection = "solo", config
            route = prepare(root, library, "library").splitlines()[0].split()
            self.assertEqual(route[0], to_classic_spec(config, mutual_models=0, play_kind="solo"))
            self.assertEqual(route[1:8], ["0", "solo", "doubles", "9", "4", "cpu", "allstar"])
            self.assertEqual(route[-1], "0")
            self.assertIn(" 2 solo grid ", prepare(root, library, "practice 2 7 easy duel"))
            self.assertFalse((root/"score").exists())
            self.assertFalse(list(root.glob("arena/*/career")))
            with self.assertRaises(ValueError):
                resolve("practice 8 7 normal team", library)
            library.go("presets")
            library.step("open")
            self.assertEqual(library.page, "root")
            with self.assertRaises(ValueError):
                resolve("library", library)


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
