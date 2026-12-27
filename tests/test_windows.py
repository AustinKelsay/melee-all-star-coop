from pathlib import Path
import tempfile
import unittest

from native.windows import command


class Windows(unittest.TestCase):
    def test_true_solo_uses_single_fighter_grid_for_both_scalings(self):
        from native.windows import local_commands
        from native.invite import local_settings
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            for scaling in ("1v1", "outnumbered"):
                spec = local_settings("7-easy-42", "none", scaling)
                for raw, mode in ((spec, None), (spec, "none"), ("7-easy-42", "none")):
                    commands = local_commands(folder, "disc.iso", raw, solo=True, team=True,
                                              partner_mode=mode, pro_pack=2)
                    self.assertIn("100 A", (folder/"0/input.txt").read_text())
                    for seat, (args, env) in enumerate(commands):
                        self.assertEqual(args[-1], f"{seat}/2/44000")
                        self.assertEqual("--hidden" in args, bool(seat))
                        self.assertEqual(env["COOP_SOLO"], "1")
                        self.assertEqual(env["COOP_CLASSIC"], local_settings(raw, "none", "1v1"))
                        for key in ("COOP_TEAM_SELECT", "COOP_GAME_SELECT", "COOP_RETURN_CPU", "COOP_PRO_PARTNER"):
                            self.assertNotIn(key, env)
                with self.assertRaises(ValueError):
                    local_commands(folder, "disc.iso", spec, solo=False)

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

    def test_boss_mount_is_separate_and_frozen_for_both_local_seats(self):
        from native import pro_ai, windows
        from unittest.mock import patch
        spec = "7-easy-33811-curated-pro+-off"
        with tempfile.TemporaryDirectory() as tmp, patch.object(pro_ai, "boss_ready") as ready:
            root = Path(tmp)
            for name in ("paired", "local", "disabled", "broken"):
                (root/name).mkdir()
            _, base = command(root/"disabled", Path("disc.iso"), 1, False, spec)
            self.assertNotIn("MELEE_PRO_AI_BOSS", base)
            ready.assert_not_called()
            ready.return_value = True
            paired = command(root/"paired", Path("disc.iso"), 1, False, spec, bosses=True)
            local = windows.local_commands(root/"local", Path("disc.iso"), spec, bosses=True, pro_pack=2)
            for _, env in [paired, *local]:
                self.assertEqual(env["MELEE_PRO_AI_BOSS"], "1")
                self.assertEqual(env["MELEE_PRO_AI_BOSS_DIR"], str(pro_ai.BOSSES/"ProAI"))
                self.assertEqual(env["MELEE_PRO_AI_DIR"], str(pro_ai.PLUS/"ProAI"))
            with patch.object(pro_ai, "boss_plus_ready", return_value=True) as full:
                for heavy in (False, True):
                    _, env = command(root/"paired", Path("disc.iso"), 1, False, spec, bosses=2, heavy_ok=heavy)
                    self.assertEqual(env["MELEE_PRO_AI_BOSS_PLUS_DIR"], str(pro_ai.BOSSES_PLUS/"ProAI"))
                    self.assertEqual(env["MELEE_PRO_AI_HEAVY"], str(int(heavy)))
                full.return_value = False
                with self.assertRaisesRegex(ValueError, "Bosses"):
                    command(root/"broken", Path("disc.iso"), 1, False, spec, bosses=2)
            ready.return_value = False
            with self.assertRaisesRegex(ValueError, "Boss pack changed"):
                command(root/"broken", Path("disc.iso"), 1, False, spec, bosses=True)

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
                "import sys; sys.path.insert(0,'tools'); import native.build_windows, native.windows; "
                "from native.invite import version; print(version())"], cwd=folder, text=True)
            # A source-only checkout uses the stock simulation. It must never
            # handshake as a client with native room objects.
            self.assertEqual(output.strip(), version(objects=False))
            self.assertNotEqual(version(objects=False), version(objects=True))

    def test_engine_requires_library_and_matching_snapshot_table(self):
        from native.invite import object_library
        with tempfile.TemporaryDirectory() as tmp:
            engine = Path(tmp) / "engine"
            engine.mkdir()
            lib = engine / "melee_game.dll"
            lib.touch()
            self.assertIsNone(object_library(Path(tmp), "win32"))
            lib.with_suffix(".snapexcl").touch()
            self.assertEqual(object_library(Path(tmp), "win32"), lib)

    def test_gui_setup_streams_verified_archive_and_reuses_cache(self):
        from hashlib import sha256
        from io import BytesIO
        from unittest.mock import patch
        from zipfile import ZipFile
        from native import build_windows, guest

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            game = root / "arena/game"
            (root / "host.exe").write_bytes(b"campaign")
            data = BytesIO()
            with ZipFile(data, "w") as z:
                z.writestr("game/melee_game.dll", b"x" * 200000)
                z.writestr("game/Sys/test", b"test")
            payload = data.getvalue()
            digest = sha256(payload).hexdigest()
            events = []
            with patch.multiple(guest, ROOT=root, GAME=game), \
                    patch.multiple(build_windows, GAME=game, WINDOWS=digest), \
                    patch("urllib.request.urlopen") as download:
                broken = BytesIO(b"corrupt")
                broken.headers = {}
                data.seek(0)
                data.headers = {"Content-Length": str(len(payload))}
                download.side_effect = [broken, data]
                with self.assertRaisesRegex(ValueError, "Windows archive"):
                    guest.setup(progress=events.append)
                self.assertFalse(game.exists())
                self.assertFalse(list(game.parent.glob("windows.*")))
                events.clear()
                guest.setup(progress=events.append)
                self.assertEqual((game / "melee_source.exe").read_bytes(), b"campaign")
                self.assertEqual(list(dict.fromkeys(e["stage"] for e in events)),
                                 ["downloading", "verifying", "extracting", "ready"])
                self.assertTrue(any(0 < e["bytes"] < e["totalBytes"] for e in events))
                self.assertEqual([e["percent"] for e in events], sorted(e["percent"] for e in events))
                self.assertEqual(events[-1]["percent"], 100)
                events.clear()
                guest.setup(progress=events.append)
                self.assertEqual([event["stage"] for event in events], ["ready"])
                (game / "melee_game.dll").unlink()
                guest.setup()
                self.assertEqual(download.call_count, 2)
                self.assertTrue((game / "melee_game.dll").is_file())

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


class LocalWindows(unittest.IsolatedAsyncioTestCase):
    async def test_volume_on_visible_seats_only(self):
        from unittest.mock import patch
        from native import windows

        def volume(call):
            args = call.args[1]
            return args[args.index("--volume")+1]

        with tempfile.TemporaryDirectory() as tmp, patch.object(windows, "ROOT", Path(tmp)), \
                patch.object(windows, "_spawn") as spawn:
            spawn.return_value.wait.return_value = 0
            for seat, level in ((0, 0), (1, 93)):
                await windows.launch(Path("disc.iso"), seat, False, volume=level)
                self.assertEqual(volume(spawn.call_args), str(level))
            for solo in (True, False):
                spawn.reset_mock()
                await windows.launch_local(Path("disc.iso"), "7-easy-42", solo=solo, volume=57)
                self.assertEqual(list(map(volume, spawn.call_args_list)), ["57", "0"])

    async def test_windows_career_uses_visible_seat_stderr_and_skips_practice(self):
        from unittest.mock import AsyncMock, patch
        from native import windows
        with tempfile.TemporaryDirectory() as tmp, patch.object(windows, "ROOT", Path(tmp)), \
                patch.object(windows, "_spawn", new_callable=AsyncMock) as spawn:
            disc = Path("disc.iso")
            spec = "7-easy-12"
            _, host = await windows.launch(disc, 0, False, spec)
            self.assertEqual(spawn.call_args.args[2]["COOP_FIGHTER_CLEARS"], "0")
            def victory(picks):
                start = "".join(f"record: v4 {i} 1 12 {i} 7 2 0 2 0 0 0 0 0 0 0 0 0\r\n" for i in range(1, 7))
                last = f"record: v8 7 1 12 7 7 2 0 2 1 0 0 0 0 0 0 0 0 0 0 15 {picks}\r\n"
                return (start + last).encode()
            (host / "campaign.log").write_bytes(victory("2 20"))
            _, guest = await windows.launch(disc, 1, False, spec)
            self.assertTrue((guest / "career").read_text().endswith(" guest\n"))
            self.assertEqual(spawn.call_args.args[2]["COOP_TROPHIES"], "66")
            self.assertEqual(spawn.call_args.args[2]["COOP_SKY"], str(Path(tmp)/".local/records/sky"))
            # Wrong-seat legacy rows must not consume a guest's game number.
            guest_win = b"record: v10 1 1 12 1 7 2 0 2 0 0 0 0 0 0 0 0 0 0 0 15 -1 -1 0 0 1 0\r\n"
            (guest / "campaign.log").write_bytes(victory("3 4") + guest_win)
            for seat, practice in ((1, True), (0, True)):
                _, folder = await windows.launch(disc, seat, practice, spec)
                self.assertFalse((folder / "career").exists())
                self.assertNotIn("COOP_FIGHTER_CLEARS", spawn.call_args.args[2])
            spawn.return_value.wait.return_value = 0
            await windows.launch_local(disc, spec, solo=True, practice_fight=1)
            self.assertFalse((spawn.call_args.args[0].parent / "career").exists())
            for solo in (True, False):
                spawn.reset_mock()
                await windows.launch_local(disc, spec, solo=solo)
                visible, hidden = spawn.call_args_list
                env = visible.args[2]
                self.assertNotIn("COOP_FIGHTER_CLEARS", hidden.args[2])
                self.assertEqual(env["COOP_TROPHIES"], "66")
                self.assertIn("8 wins" if solo else "15 wins", env["COOP_BEST"])
                self.assertEqual(int(env["COOP_FIGHTER_CLEARS"]), (1 << 2 | 1 << 20) + int(not solo))
                (visible.args[0] / "campaign.log").write_bytes(victory("0 25"))
                (hidden.args[0] / "campaign.log").write_bytes(victory("3 4"))

    def test_solo_pro_and_cpu_or_couch_commands(self):
        from native import windows, pro_ai
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            for solo, level, pack in ((True, "pro", 2), (True, 5, 1), (False, "pro", 0)):
                spec = "7-easy-22-curated-" + ("pro+" if pack == 2 else "competitive")
                commands = windows.local_commands(folder, Path("my disc.iso"), spec, solo=solo,
                    team=solo, walk=True, fullscreen=solo, partner=0, partner_level=level,
                    partner_mode=("pro" if level == "pro" else "cpu") if solo else None,
                    practice_fight=3, rule_preset="allstar", rule_mask=0, from_launcher=True, pro_pack=pack)
                self.assertEqual((folder/"seats").read_bytes(), bytes(4096))
                self.assertEqual(len(commands), 2)
                for seat, (args, env) in enumerate(commands):
                    work = folder/str(seat)
                    self.assertEqual(args[args.index("--arena-test")+1], f"{seat}/2/44000")
                    self.assertEqual("--true-widescreen=fit" in args, not seat)
                    self.assertEqual(args[args.index("--volume")+1], "0" if seat else "35")
                    self.assertEqual(args[args.index("--iso")+1], "my disc.iso")
                    self.assertEqual("--headless" in args, bool(seat))
                    self.assertEqual("--hidden" in args, bool(seat))
                    self.assertEqual("--fullscreen" in args, solo and not seat)
                    self.assertEqual("COOP_FULLSCREEN" in env, solo and not seat)
                    self.assertEqual(env["YOUGAME_AGENT_COPY"], "1")
                    if not seat and not solo:
                        self.assertIn("1152x648", args)
                    self.assertIn("showping 0", (work/"settings.ini").read_text())
                    self.assertEqual("100 A" in (work/"input.txt").read_text(), bool(seat) or not solo)
                    for key in ("COOP_NATIVE", "COOP_PAIR", "COOP_PRACTICE"):
                        self.assertNotIn(key, env)
                    for key in ("COOP_WINDOW", "COOP_WALK", "COOP_FROM_LAUNCHER", "MELEE_PRO_AI_NO_DOWNLOAD"):
                        self.assertEqual(env[key], "1")
                    for key in ("COOP_TEAM_SELECT", "COOP_GAME_SELECT", "COOP_SOLO"):
                        self.assertEqual(key in env, solo)
                    self.assertEqual(env.get("COOP_RETURN_CPU"), f"0/{7 if level=='pro' else level}" if solo else None)
                    self.assertEqual("COOP_PRO_PARTNER" in env, solo and level == "pro")
                    self.assertEqual(env.get("COOP_PRO_AI"), str(pack) if pack else None)
                    self.assertEqual(env.get("MELEE_PRO_AI_DIR"),
                                     str((pro_ai.PLUS if pack == 2 else windows.GAME)/"ProAI") if pack else None)
                    self.assertEqual(env["COOP_CLASSIC"], spec)
                    self.assertEqual(env["COOP_SEATS_FILE"], str(folder/"seats"))
                    self.assertEqual(env["COOP_RULE_MASK"], "0")
                    self.assertEqual(env["COOP_RULE_PRESET"], "allstar")
                    self.assertEqual(env["COOP_FIGHT"], "3")
                    self.assertEqual(env.get("COOP_GUEST"), "1" if seat else None)
                    self.assertEqual(env.get("MELEE_NO_GC_ADAPTER"), "1" if seat else None)
                    self.assertEqual(env.get("SDL_AUDIODRIVER"), "dummy" if seat else None)

    async def test_each_exit_cancellation_and_failed_spawn_reap_both_seats(self):
        import asyncio
        import os
        import sys
        from unittest.mock import patch
        from native import windows

        spawn = asyncio.create_subprocess_exec
        for stop in (0, 1, "cancel", "spawning", "fail"):
            children = []
            started, release = asyncio.Event(), asyncio.Event()

            async def create(*args, **kwargs):
                self.assertFalse({"COOP_PAIR", "COOP_NATIVE"} & kwargs["env"].keys())
                if stop == "fail" and children:
                    raise OSError("second seat failed")
                code = "raise SystemExit(3)" if len(children) == stop else "import time; time.sleep(45)"
                child = await spawn(sys.executable, "-c", code, **kwargs)
                children.append(child)
                if len(children) == 2:
                    started.set()
                    if stop == "spawning":
                        await release.wait()
                return child

            with tempfile.TemporaryDirectory() as tmp, patch.object(windows, "ROOT", Path(tmp)), \
                    patch.dict(os.environ, COOP_PAIR="1", COOP_NATIVE="1"), \
                    patch.object(asyncio, "create_subprocess_exec", create):
                task = asyncio.create_task(windows.launch_local(Path("disc.iso"), "7-easy-42"))
                if stop in ("cancel", "spawning"):
                    await asyncio.wait_for(started.wait(), 3)
                    task.cancel()
                    release.set()
                    with self.assertRaises(asyncio.CancelledError):
                        await task
                elif stop == "fail":
                    with self.assertRaisesRegex(OSError, "second seat"):
                        await task
                else:
                    self.assertEqual(await asyncio.wait_for(task, 5), 3)
                self.assertEqual(len(children), 1 if stop == "fail" else 2)
                self.assertTrue(all(p.returncode is not None for p in children))
