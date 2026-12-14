from pathlib import Path
import tempfile
import unittest

from native.windows import command


class Windows(unittest.TestCase):
    def test_local_seats_hide_only_ping_and_preserve_roster_control(self):
        import subprocess
        import sys
        with tempfile.TemporaryDirectory() as tmp:
            seat = Path(tmp)
            for controls in ([], ["--game-select"]):
                launch = [sys.executable, "tools/native/seat.py", tmp, "0", "0", *controls]
                subprocess.run(launch, check=True)
                paired = (seat/"settings.ini").read_text()
                script = (seat/"input.txt").read_text()
                self.assertNotIn("showping", paired)
                self.assertEqual("100 A" in script, not controls)
                subprocess.run([*launch, "--local"], check=True)
                self.assertEqual((seat/"settings.ini").read_text(), paired + "showping 0\n")
                self.assertEqual((seat/"input.txt").read_text(), script)

    def test_player_owns_native_coin_after_entering_select(self):
        from native.seat import prepare
        with tempfile.TemporaryDirectory() as tmp:
            seat = Path(tmp)
            prepare(seat, 0, False, game_select=True)
            script = (seat/"input.txt").read_text()
            self.assertIn("480 A", script)
            self.assertEqual(script.split("@scene 8\n")[1], "0\n@match\n0\n")
            prepare(seat, 1, False)
            self.assertIn("100 A", (seat/"input.txt").read_text())

    def test_plus_launch_uses_only_its_checked_model_folder(self):
        from native import pro_ai
        from native.portable import guest_files
        self.assertIn("Models.cmd", dict(guest_files()))
        with tempfile.TemporaryDirectory() as tmp:
            for choice in ("competitive", "pro", "pro+", "adaptive+"):
                folder=Path(tmp)/choice
                folder.mkdir()
                _, env = command(folder,Path("disc.iso"),1,False,"7-easy-33811-curated-"+choice+"-off")
                self.assertEqual(env.get("COOP_PRO_AI"),
                                 "2" if choice.endswith("+") else "1" if choice=="pro" else None)
                self.assertEqual(env.get("MELEE_PRO_AI_DIR"),
                                 str(pro_ai.PLUS/"ProAI") if choice.endswith("+") else None)
                self.assertEqual(env["MELEE_PRO_AI_NO_DOWNLOAD"],"1")

    def test_package_rejects_outdated_guest_instructions_and_commands(self):
        from io import BytesIO
        from zipfile import ZipFile
        from native.check_portable import check_guest_files
        from native.portable import guest_files

        root = Path(__file__).resolve().parents[1]
        files = dict(guest_files())
        for name in ("diagnostics.py", "report.py"):
            files["App/tools/native/"+name] = (root/"tools/native"/name).read_bytes()
        for stale in (None, *files):
            with ZipFile(BytesIO(), "w") as archive:
                for name, data in files.items():
                    archive.writestr(name, b"old build" if name == stale else data)
                if stale:
                    with self.assertRaisesRegex(ValueError, stale):
                        check_guest_files(archive)
                else:
                    check_guest_files(archive)

    def test_guest_is_private_with_local_audio_and_adapter(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            args, env = command(path, Path("my disc.iso"), 1, False)
            self.assertEqual(args[args.index("--arena-test")+1], "1/2/44000")
            self.assertEqual(args[args.index("--iso")+1], "my disc.iso")
            self.assertEqual(env["COOP_GUEST"], "1")
            self.assertEqual(env["YOUGAME_AGENT_COPY"], "1")
            self.assertEqual(env["MELEE_PRO_AI_NO_DOWNLOAD"], "1")
            self.assertNotIn("MELEE_NO_GC_ADAPTER", env)
            self.assertNotIn("COOP_PRACTICE", env)
            self.assertNotIn("--headless", args)
            self.assertIn("@match", (path/"input.txt").read_text())
            self.assertNotIn("@loop", (path/"input.txt").read_text())
            self.assertNotIn("showping", (path/"settings.ini").read_text())

    def test_practice_uses_guest_script(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)
            _, env = command(path, Path("disc.iso"), 1, True)
            self.assertEqual(env["COOP_PRACTICE"], "1")
            self.assertIn("@loop 24\n0 cy=-127\n8\n", (path/"input.txt").read_text())

    def test_kit_matches_host_and_is_self_contained(self):
        import subprocess
        import sys
        import zipfile
        from native.kit import pack
        from native.invite import version
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            pack(folder / "kit.zip")
            with zipfile.ZipFile(folder / "kit.zip") as archive:
                for name in archive.namelist():
                    self.assertTrue(name.startswith(("tools/", "src/")) or
                                    name in ("Setup.cmd", "Join.cmd", "START-HERE.txt"))
                    self.assertNotIn(".local", name)
                archive.extractall(tmp)
            output = subprocess.check_output([sys.executable, "-I", "-c",
                "import sys; sys.path.insert(0,'tools'); import native.build_windows; "
                "from native.invite import version; print(version())"], cwd=folder, text=True)
            self.assertEqual(output.strip(), version())

    def test_portable_installs_once_and_recovers_missing_game(self):
        from native.guest import install
        from unittest.mock import Mock
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            game = root/"game"
            exe = root/"campaign.exe"
            exe.write_bytes(b'custom')
            def extract():
                game.mkdir(exist_ok=True)
                (game/"melee_source.exe").write_bytes(b'stock')
                (game/"melee_game.dll").write_bytes(b'library')
                (game/"Sys").mkdir(exist_ok=True)
            release = Mock(side_effect=extract)
            install(game, exe, release)
            install(game, exe, release)
            release.assert_called_once()
            self.assertEqual((game/"melee_source.exe").read_bytes(), b'custom')
            (game/"melee_game.dll").unlink()
            install(game, exe, release)
            self.assertEqual(release.call_count, 2)

    def test_guest_honors_invited_roster(self):
        for team in (False, True):
            with tempfile.TemporaryDirectory() as tmp:
                folder = Path(tmp)
                _, env = command(folder, Path("disc.iso"), 1, False, "7-easy-42", team=team)
                for flag in ("COOP_GAME_SELECT", "COOP_TEAM_SELECT"):
                    self.assertEqual(env.get(flag), "1" if team else None)
                self.assertEqual("100 A" in (folder / "input.txt").read_text(), not team)
