import os
from pathlib import Path
import subprocess
import unittest


class ClassicLaunch(unittest.TestCase):
    def launch(self, target, *args):
        env = os.environ.copy()
        for key in ("SANCTUARY", "MAKEFLAGS", "MAKELEVEL", "MAKEOVERRIDES", "ROUTE", "SEED",
                    "LENGTH", "DIFFICULTY", "STAGES", "AI", "ITEMS", "LINEUP", "GOALS", "FINALE"):
            env.pop(key, None)

        return subprocess.check_output(
            ["make", "-n", "--no-print-directory", target, *args], text=True, env=env,
            stderr=subprocess.STDOUT,
            cwd=Path(__file__).resolve().parents[1])

    def test_room_defaults_and_fallback(self):
        for target in ("solo", "classic", "native-classic"):
            flag = "--walk" if target == "native-classic" else "SANCTUARY=walk"
            self.assertIn(flag, self.launch(target))
            self.assertNotIn(flag, self.launch(target, "SANCTUARY=menu"))
        self.assertNotIn("SANCTUARY=walk", self.launch("play"))

    def test_featured_routes_use_existing_launchers_and_previews(self):
        routes = {
            "first": "7-easy-33811",
            "boss": "7-easy-33811-curated-vanilla-curated-themed-teamwork-boss",
            "doubles": "13-normal-33811-curated-progressive-off-themed-doubles-encore",
        }
        for target in ("solo", "classic", "native-classic", "route-preview", "challenge-preview"):
            self.assertIn('"13-normal-random"', self.launch(target))
            for name, spec in routes.items():
                with self.subTest(target=target, route=name):
                    self.assertIn(f'"{spec}"', self.launch(target, f"ROUTE={name}"))
        self.assertIn('"7-hard-0-curated-vanilla-off-themed-teamwork-boss"',
                      self.launch("solo", "ROUTE=boss", "DIFFICULTY=hard", "SEED=0", "ITEMS=off"))
        with self.assertRaises(subprocess.CalledProcessError) as error:
            self.launch("solo", "ROUTE=typo")
        self.assertIn("make routes", error.exception.output)
