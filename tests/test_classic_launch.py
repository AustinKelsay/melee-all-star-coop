import os
from pathlib import Path
import subprocess
import unittest


class ClassicLaunch(unittest.TestCase):
    def launch(self, target, *args):
        env = os.environ.copy()
        for key in ("PARTNER", "FIGHT", "PRACTICE", "SANCTUARY", "MAKEFLAGS", "MAKELEVEL", "MAKEOVERRIDES", "ROUTE", "SEED",
                    "MODE", "LENGTH", "DIFFICULTY", "STAGES", "AI", "ITEMS", "LINEUP", "GOALS", "FINALE"):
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

    def test_trained_partner_is_solo_only_and_independent_of_rivals(self):
        self.assertIn("PARTNER=pro ", self.launch("solo", "PARTNER=pro", "ROUTE=first"))
        self.assertIn("curated-pro-off", self.launch("solo", "PARTNER=pro", "AI=pro", "FIGHT=1"))
        self.assertNotIn("PARTNER=pro", self.launch("solo", "AI=pro"))
        for goal, value in [("classic","pro"), ("native-classic","pro"), ("solo","unknown"), ("solo","")]:
            with self.assertRaises(subprocess.CalledProcessError):
                self.launch(goal, "PARTNER="+value)

    def test_trained_examples_launch_the_claimed_models(self):
        help_text=self.launch("routes")
        for example, spec in (
                ("solo ROUTE=first SEED=112 AI=adaptive+ PARTNER=pro", '7-easy-112-curated-adaptive+-off"'),
                ("classic ROUTE=first SEED=1055 AI=pro+", '7-easy-1055-curated-pro+-off"'),
                ("solo ROUTE=first AI=adaptive PARTNER=pro", '7-easy-33811-curated-adaptive-off"'),
                ("classic ROUTE=first AI=pro FIGHT=1", '7-easy-33811-curated-pro-off" "1"')):
            self.assertIn("make "+example, help_text)
            self.assertIn(spec, self.launch(*example.split()))

    def test_featured_examples_launch_the_claimed_choices(self):
        help_text=self.launch("routes")
        for options, suffix in (
                ("ROUTE=first LINEUP=captains FIGHT=3", 'off-captains" "3"'),
                ("MODE=adventure ROUTE=boss", 'themed-teamwork-boss-adventure"'),
                ("MODE=roguelike ROUTE=boss", 'themed-teamwork-boss-roguelike"'),
                ("MODE=roguelike ROUTE=first SEED=1", '7-easy-1-curated-competitive-off-shuffle-classic-elite-roguelike"')):
            with self.subTest(options=options):
                self.assertIn("make solo "+options,help_text)
                self.assertIn(suffix,self.launch("solo",*options.split()))

    def test_single_fight_is_local_manual_and_bounded(self):
        for target in ("solo", "classic"):
            for number in ("final", "7"):
                line = self.launch(target, "ROUTE=boss", "FIGHT="+number)
                self.assertTrue(line.rstrip().endswith('teamwork-boss" "7"'), line)
                self.assertNotIn("--practice", line)
            self.assertTrue(self.launch(target, "LENGTH=25", "FIGHT=24").rstrip().endswith('"24"'))
            for value in ("0", "8", "01", "-1", "", "3 4", "maybe", "%"):
                with self.assertRaises(subprocess.CalledProcessError):
                    self.launch(target, "ROUTE=boss", "FIGHT="+value)
            with self.assertRaises(subprocess.CalledProcessError):
                self.launch(target, "FIGHT=3", "PRACTICE=1")
        for target in ("native-classic", "practice", "play"):
            with self.assertRaises(subprocess.CalledProcessError):
                self.launch(target, "FIGHT=final")
        self.assertIn("--practice", self.launch("classic", "PRACTICE=1"))

    def test_live_roster_selection_at_sandbox_boundary(self):
        import shutil
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            # Exercise the actual shell argument assembly without a disc or binary.
            root = Path(tmp)
            script = root / "tools/arena/play.sh"
            script.parent.mkdir(parents=True)
            shutil.copy(Path(__file__).resolve().parents[1] / "tools/arena/play.sh", script)
            game = root / ".local/arena/MeleeUnlocked-1.0.70/melee_game.so"
            game.parent.mkdir(parents=True)
            game.touch()
            host = root / ".local/host/port/linux/full/melee_source"
            host.parent.mkdir(parents=True)
            host.touch(mode=0o755)
            for name, body in (("bwrap", 'echo "$@"'), ("python3", 'echo 7-easy-42')):
                stub = root / name
                stub.write_text("#!/bin/sh\n" + body + "\n")
                stub.chmod(0o755)
            for flag, select, team, direct in [
                    ("", None, True, True), ("--solo", None, True, True),
                    ("--solo", "grid", False, False), ("", "grid", False, False),
                    ("--solo", "native", False, True), ("--pair", None, False, False),
                    ("--pair", "doubles", True, True), ("--practice", None, False, False),
                    ("stream", None, False, False)]:
                with self.subTest(flag=flag, select=select):
                    env = dict(PATH=f"{root}:/usr/bin", HOME=tmp, DISPLAY=":99", COOP_VIRTUAL="1", COOP_VOLUME="67")
                    if select:
                        env["SELECT"] = select
                    if flag == "stream":
                        env["COOP_STREAM_FILE"] = str(game)
                        flag = ""
                    args = subprocess.check_output([script, game, flag, "7-easy-42"], env=env, text=True)
                    self.assertIn("--setenv COOP_VOLUME 67", args)
                    self.assertIn("--setenv COOP_RENDER_SCALE 1", args)
                    self.assertIn("--true-widescreen=fit", args)
                    self.assertIn('--window "$size" --scale "$COOP_RENDER_SCALE" --volume "${COOP_VOLUME:-35}"', args)
                    self.assertIn("--headless --hidden --volume 0", args)
                    self.assertEqual("COOP_TEAM_SELECT 1" in args, team)
                    self.assertEqual("COOP_GAME_SELECT 1" in args, direct)
