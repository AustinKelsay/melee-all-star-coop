import os
from pathlib import Path
import subprocess
import unittest


class ClassicLaunch(unittest.TestCase):
    def test_room_defaults_and_fallback(self):
        env = os.environ.copy()
        for key in ("SANCTUARY", "MAKEFLAGS", "MAKELEVEL", "MAKEOVERRIDES"):
            env.pop(key, None)

        def launch(target, *args):
            return subprocess.check_output(
                ["make", "-n", "--no-print-directory", target, *args], text=True, env=env,
                cwd=Path(__file__).resolve().parents[1])

        for target in ("solo", "classic", "native-classic"):
            flag = "--walk" if target == "native-classic" else "SANCTUARY=walk"
            self.assertIn(flag, launch(target))
            self.assertNotIn(flag, launch(target, "SANCTUARY=menu"))
        self.assertNotIn("SANCTUARY=walk", launch("play"))
