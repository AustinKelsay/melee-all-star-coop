import unittest
from native.relay import routes, valid
from native.invite import classic_settings, parse, invite


class Native(unittest.TestCase):
    def test_linux_registration_and_private_guest_lobby(self):
        """Run the real launcher and records CLI with disposable seats and no game."""
        import os
        from pathlib import Path
        import shutil
        import subprocess
        import tempfile

        source = Path(__file__).resolve().parents[1]
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for name in ("arena/play.sh", "records.py", "native/invite.py", "native/seat.py"):
                dest = root / "tools" / name
                dest.parent.mkdir(parents=True, exist_ok=True)
                shutil.copy(source / "tools" / name, dest)
            (root / "tools/native/pro_ai.py").write_text("print(0)")
            game = root / ".local/arena/MeleeUnlocked-1.0.70"
            game.mkdir(parents=True)
            (game / "melee_game.so").touch()
            host = root / ".local/host/port/linux/full/melee_source"
            host.parent.mkdir(parents=True)
            host.touch(mode=0o700)
            # Capture the environment actually passed into the visible window.
            wrapper = root / "bwrap"
            wrapper.write_text("""#!/bin/bash
while (($#)); do
    case $1 in
        --setenv) export "$2=$3"; shift 3 ;;
        --bind) if [[ $3 == /work ]]; then work=$2; fi; shift 3 ;;
        *) shift ;;
    esac
done
env | grep -E '^(COOP_|MELEE_PRO_AI_)' > "$work/environment"
""")
            wrapper.chmod(0o700)
            spec = "7-easy-42-curated-vanilla-off-shuffle-off-elite"
            def launch(flag, rules, fight="", **extra):
                # The model stub changes between launches and can retain the same size and mtime.
                env = dict(PATH=tmp + os.pathsep + os.environ["PATH"], HOME=tmp, DISPLAY=":99",
                           PYTHONDONTWRITEBYTECODE="1", **extra)
                result = subprocess.run(["tools/arena/play.sh", host, flag, rules, fight], cwd=root,
                                        env=env, text=True, check=True, capture_output=True, timeout=10)
                return Path(result.stdout.split(": ", 1)[1].strip())

            guest = launch("--pair", spec + "-roguelike", COOP_NATIVE_SEAT="1")
            self.assertIn("COOP_RENDER_SCALE=3\n", (guest / "environment").read_text())
            virtual = launch("--solo", spec, COOP_VIRTUAL="1")
            self.assertIn("COOP_RENDER_SCALE=1\n", (virtual / "environment").read_text())
            override = launch("--solo", spec, COOP_RENDER_SCALE="2")
            self.assertIn("COOP_RENDER_SCALE=2\n", (override / "environment").read_text())
            self.assertTrue((guest / "career").read_text().endswith(" guest\n"))
            self.assertIn("COOP_TROPHIES=0\n", (guest / "environment").read_text())
            self.assertIn("COOP_SKY=/sky\n", (guest / "environment").read_text())
            (guest / "1/output").write_bytes(b"record: v10 1 1 42 1 7 2 0 2 0 0 0 0 1 0 0 2 0 0 0 15 -1 -1 0 2 1 0\n")
            for flag, campaign, mode, extra in (("--pair", "-adventure", "guest", {"COOP_NATIVE_SEAT": "1"}),
                                                 ("--pair", "", "native", {"COOP_NATIVE_SEAT": "0"}),
                                                 ("--solo", "-roguelike", "solo", {}), ("", "-adventure", "local", {})):
                folder = launch(flag, spec + campaign, **extra)
                self.assertTrue((folder / "career").read_text().endswith(" " + mode + "\n"))
                self.assertIn("COOP_BEST=1 win ", (folder / "environment").read_text())
            for folder in (launch("--pair-practice", spec, COOP_NATIVE_SEAT="1"),
                           launch("--solo", spec, "1"), launch("", spec, COOP_VIRTUAL="1"),
                           launch("--pair", spec), launch("", "")):
                self.assertFalse((folder / "career").exists())
                self.assertNotIn("COOP_TROPHIES", (folder / "environment").read_text())

            (root / "tools/native/pro_ai.py").write_text("print(1)")
            for tier in (1, 2):
                folder = launch("--pair", "7-easy-42-curated-pro", COOP_NATIVE_SEAT="0",
                                MELEE_PRO_AI_BOSS="1", COOP_FROM_LAUNCHER="1",
                                MELEE_PRO_AI_BOSS_TIER=str(tier), MELEE_PRO_AI_HEAVY="0")
                env = (folder / "environment").read_text()
                self.assertIn("MELEE_PRO_AI_HEAVY=0", env)
                self.assertEqual("MELEE_PRO_AI_BOSS_PLUS_DIR=/bosses-plus" in env, tier == 2)

    def test_optional_portable_guide_is_binary_and_checked_at_zip_root(self):
        from io import BytesIO
        from pathlib import Path
        from tempfile import TemporaryDirectory
        from unittest.mock import patch
        from zipfile import ZipFile
        from native import portable, check_portable

        with TemporaryDirectory() as tmp, patch.object(portable, "ROOT", Path(tmp)):
            guide = Path(tmp) / "dist/The_Last_Heart_Player_Guide.pdf"
            self.assertNotIn(guide.name, dict(portable.guest_files()))
            guide.parent.mkdir()
            guide.write_bytes(b"%PDF-1.7\n\xff\n")
            with ZipFile(BytesIO(), "w") as archive:
                for name, data in portable.guest_files():
                    archive.writestr(name, data)
                for script in ("diagnostics.py", "report.py"):
                    archive.write(check_portable.ROOT / "tools/native" / script, "App/tools/native/" + script)
                self.assertEqual(archive.read(guide.name), guide.read_bytes())
                check_portable.check_guest_files(archive)
                guide.write_bytes(b"changed")
                with self.assertRaisesRegex(ValueError, "Guide.pdf"):
                    check_portable.check_guest_files(archive)

    def test_team_select_is_a_host_option_for_live_classic(self):
        sdp = 'v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n'
        for reply in (True, False):
            code = invite(sdp, "stamp", True, False, reply, "7-easy-42", walk=True, team=True)
            self.assertEqual(parse(code, "stamp", reply, with_team=True),
                             (sdp, True, False, "7-easy-42", True, True))
            with self.assertRaises(ValueError):
                parse(code, "stamp", reply)
            for practice, classic in ((True,"7-easy-42"), (False,None)):
                with self.assertRaises(ValueError):
                    invite(sdp, "stamp", True, practice, reply, classic, team=True)

    def test_room_is_echoed_for_classic_only(self):
        sdp = 'v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n'
        for reply in (True, False):
            code = invite(sdp, "stamp", True, False, reply, "13-normal-42", walk=True)
            self.assertEqual(parse(code, "stamp", reply), (sdp, True, False, "13-normal-42", True))
            with self.assertRaises(ValueError):
                parse(code.replace(":13-normal-42",""), "stamp", reply)
            with self.assertRaises(ValueError):
                invite(sdp, "stamp", True, False, reply, walk=True)

    def test_classic_settings_follow_the_host(self):
        sdp = 'v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n'
        config = '13-normal-4294967295'
        for reply in (True, False):
            code = invite(sdp, 'abc', False, False, reply, config)
            self.assertEqual(parse(code, 'abc', reply), (sdp, False, False, config, False))
            for bad in ['8-normal-1', '13-hard--1', '13-hard-4294967296', '7-expert-3', '7-easy-4 ']:
                with self.assertRaises(ValueError):
                    parse(code.replace(config, bad), 'abc', reply)

    def test_host_selects_rules_and_rolls_a_seed_only_once(self):
        from unittest.mock import patch
        sdp = 'v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n'
        for rules in ('', '-curated', '-competitive', '-home', '-chaos', '-home-vanilla',
                      '-competitive-progressive-classic', '-curated-competitive-curated',
                      '-home-progressive-curated-themed-teamwork-encore',
                      '-home-progressive-curated-themed-doubles-encore',
                      '-home-progressive-curated-themed-doubles-boss',
                      '-home-progressive-curated-themed-teamwork', '-competitive-vanilla-off-shuffle-off',
                      '-home-progressive-curated-themed', '-competitive-vanilla-off-shuffle'):
            with patch('native.invite.secrets.randbits', return_value=33811) as roll:
                spec = classic_settings('13-normal-random' + rules, generate=True)
                self.assertEqual(spec, '13-normal-33811' + rules)
                for reply in (True, False):
                    code = invite(sdp, 'abc', False, False, reply, spec)
                    self.assertEqual(parse(code, 'abc', reply)[3], spec)
                roll.assert_called_once_with(32)
        for suffix in ('-random', '-1-', '-1-fountain', '-1-home-', '-1-home-unfair',
                       '-1-home-vanilla-', '-1-home-competitive-all', '-1-home-vanilla-off-extra', '-1-home-vanilla-off-shuffle-unknown',
                       '-1-home-vanilla-off-shuffle-classic-unknown'):
            with self.assertRaises(ValueError):
                classic_settings('7-easy' + suffix)

    def test_chaos_invites_preserve_masks_and_mode(self):
        sdp = 'v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n'
        for mode in ('classic', 'adventure', 'roguelike'):
            base = f'13-normal-42-chaos-pro-off-shuffle-classic-boss-{mode}-mixed'
            for mask in ('f', '1f', '20', '40', '60', '7f'):
                spec = base + ':' + mask
                for reply in (False, True):
                    code = invite(sdp, 'abc', False, False, reply, spec, walk=True, team=True)
                    decoded = parse(code, 'abc', reply, with_team=True)
                    self.assertEqual(decoded[3:], (base if mask == 'f' else spec, True, True))
            for mask in ('0', '07', '80', '7F', '100'):
                with self.assertRaises(ValueError):
                    classic_settings(base + ':' + mask)

    def test_ai_rules_extend_canonical_invites(self):
        base = "7-normal-42-curated-pro-off-shuffle-classic-elite-classic-off-"
        for tail in ("std-off-chill", "ff0:kb125-all-standard", "kb150-bosses-fast"):
            code = invite("v=0\r\nm=application 9 udp data\r\n", "abc", False, False, False, base + tail)
            self.assertEqual(parse(code, "abc", False)[3], base + tail)
        for bad in ("std", "std-all", "ff0-bosses-standard", "std-x-fast", "std-all-x", "-off-fast"):
            with self.assertRaises(ValueError):
                classic_settings(base + bad)

    def test_gameplay_modifiers_are_canonical_in_both_directions(self):
        sdp = 'v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n'
        for mode in ('classic', 'adventure', 'roguelike'):
            base = f'13-normal-42-chaos-pro-off-shuffle-classic-boss-{mode}-'
            for special in ('off', 'mixed', 'frequent:7f'):
                for token in ('ff0', 'kb125', 'kb150', 'ff0:kb125', 'ff0:kb150'):
                    spec = base + special + '-' + token
                    for reply in (False, True):
                        code = invite(sdp, 'abc', False, False, reply, spec, walk=True, team=True)
                        self.assertEqual(parse(code, 'abc', reply, with_team=True)[3:], (spec, True, True))
            for bad in ('off', 'off-', 'off-ff1', 'off-kb100', 'off-kb125:ff0', 'off-ff0:ff0',
                        'off:7-ff0', 'mixed-ff0:', 'mixed-ff0-kb150', 'off-KB150', 'mixed:f-ff0'):
                with self.subTest(bad=bad), self.assertRaises(ValueError):
                    classic_settings(base + bad)

    def test_fixed_game_routes(self):
        host, guest = routes(0), routes(1)
        self.assertEqual(host[0], (44101, 44201))
        self.assertEqual(host[-1], (44480, 44481))
        self.assertEqual(len(set(host)), 11)
        self.assertEqual(guest, [(b, a) for a,b in host])
        self.assertTrue(valid(b'\x0ahello'))
        for datagram in (b'', b'\0', b'\x0bhello', 'string', bytes(2050)):
            self.assertFalse(valid(datagram))

    def test_compatible_reply_only(self):
        sdp = 'v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n'
        code = invite(sdp, 'abc', True, True, False)
        self.assertEqual(parse(code, 'abc', False), (sdp, True, True, None, False))
        for broken, build, answer in [(code, 'xyz', False), (code, 'abc', True),
                                      (code[:-4], 'abc', False)]:
            with self.assertRaises(ValueError):
                parse(broken, build, answer)

    def test_delay_only_the_retry_even_when_it_reuses_the_first_route(self):
        import tempfile
        from pathlib import Path
        from unittest.mock import patch
        from native.late_retry import PAD_329, delay_retry
        with tempfile.TemporaryDirectory() as tmp, patch('asyncio.get_running_loop') as loop, patch('builtins.print'):
            replay = Path(tmp)/'Encounter-002.slp'
            out = []
            receive = delay_retry(out.append, replay)
            target = b'\x01' + PAD_329
            receive(target)
            receive(b'\x01before retry')
            loop.return_value.call_later.assert_not_called()
            replay.touch()
            receive(target)
            receive(b'\x01late')
            receive(b'\x01later')
            receive(b'\x00arena')
            self.assertEqual(out, [target, b'\x01before retry', target, b'\x00arena'])
            loop.return_value.call_later.call_args.args[1]()
            self.assertEqual(out[-2:], [b'\x01late', b'\x01later'])

    def test_relay_discards_unexpected_sources(self):
        from native.relay import Route
        packets = []
        route = Route(1, 44301, packets.append)
        route.datagram_received(b'wrong port', ('127.0.0.1', 44302))
        route.datagram_received(b'wrong address', ('192.0.2.1', 44301))
        route.datagram_received(bytes(2049), ('127.0.0.1', 44301))
        route.datagram_received(b'pad', ('127.0.0.1', 44301))
        self.assertEqual(packets, [b'\x01pad'])


class GuestRecording(unittest.TestCase):
    def test_the_actual_guest_report_must_follow_host_scene_order(self):
        from native.check import verify_guest_report
        report = "Fight 1  confirmed abc\nSanctuary 1  confirmed\nFight 2  confirmed def\n"
        host = ("coop: confirmed game 1 with peer\nsanctuary: confirmed scene 2 with peer\n"
                "coop: confirmed game 3 with peer\n")
        verify_guest_report(report, host, [b'abc', b'def'])
        verify_guest_report("Fight 1  confirmed abc\n", "coop: confirmed game 1 with peer\n", [b'abc'])
        for bad in (report.replace("def","abc"),report.replace("Sanctuary 1  confirmed\n","")+
                    "Fight 3  unconfirmed\n", report.replace("Fight 2  confirmed","Fight 2  unconfirmed")):
            with self.assertRaisesRegex(ValueError,"Report.cmd"):
                verify_guest_report(bad, host, [b'abc', b'def'])

    def test_the_replay_belongs_to_the_just_extracted_guest(self):
        from pathlib import Path
        from native.check import wine_recording
        root=Path("/test")
        kit="Windows Guest.A1b2c3"
        local="App/.local/arena/play.aa_123"
        reported=fr"C:\{kit}\App\.local\arena\play.aa_123"
        self.assertEqual(wine_recording(root,kit,reported),root/"prefix/drive_c"/kit/local)
        for wrong in (reported.replace(kit,"Windows Guest"),reported.replace("C:", "D:"),
                      reported.replace(kit,"Windows Guest.old123"),r"C:\other\play.aa_123",
                      reported.replace("play.aa_123","..")):
            with self.assertRaises(ValueError):
                wine_recording(root,kit,wrong)


class Results(unittest.TestCase):
    def test_only_completed_peer_confirmed_fights_get_a_signature(self):
        from native.report import summaries
        from test_arena import replay
        import tempfile
        from pathlib import Path
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            log = "netplay summary: mode direct frames 25 secs 1 ping p50 83 p95 90 max 100 rollbacks 13 max-rollback 2 stalls 4 held-up 0 fell-behind 0 desyncs 0 result completed\n"
            (root/"port.log").write_text(log)
            output = root/"output"
            output.write_text("coop: result mismatch game 1\n")
            (root/"Encounter-001.slp").write_bytes(replay(*[(f,p,0) for p in range(4) for f in (-1,0)]))
            self.assertEqual(summaries(root), [])
            output.write_text("coop: confirmed game 1 with peer\n")
            line, = summaries(root)
            self.assertRegex(line, r"Fight 1  [a-f0-9]{20}  83 ms  13 rollbacks  4 stalls")
            # On Windows the async engine logger uses a separate stream.
            output.write_text("arena: room rev 13\n")
            (root/"campaign.log").write_text("coop: confirmed game 1 with peer\n")
            self.assertEqual(summaries(root), [line])
            (root/"port.log").write_text(log * 3)
            (root/"Encounter-003.slp").write_bytes((root/"Encounter-001.slp").read_bytes())
            (root/"campaign.log").write_text("coop: confirmed game 1 with peer\nsanctuary: confirmed scene 2 with peer\ncoop: confirmed game 3 with peer\n")
            self.assertEqual(summaries(root), [line, line.replace("Fight 1", "Fight 2")])
            (root/"port.log").write_text(log.replace("desyncs 0","desyncs 1"))
            self.assertEqual(summaries(root), [])

    def test_saved_report_keeps_each_code_with_its_own_connection_stats(self):
        from native.diagnostics import details
        from native.report import summaries
        from test_arena import replay
        from pathlib import Path
        import tempfile

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            rows = [f"netplay summary: mode direct frames 25 secs 1 ping p50 {ping} p95 90 max 100 "
                    "rollbacks 13 max-rollback 2 stalls 4 desyncs 0 result completed\n"
                    for ping in (81,82,83,84,85)]
            (root/"port.log").write_text("".join(rows))
            for scene in (1,3,5):
                (root/f"Encounter-{scene:03}.slp").write_bytes(
                    replay(*[(f,p,scene) for p in range(4) for f in (-1,0)]))
            (root/"campaign.log").write_text(
                "coop: confirmed game 1 with peer\nsanctuary: confirmed scene 2 with peer\n"
                "coop: confirmed game 3 with peer\nsanctuary: confirmed scene 4 with peer\n"
                "coop: confirmed game 5 with peer\n")
            codes = [s.split()[2] for s in summaries(root)]
            self.assertEqual(len(set(codes)),3)
            report = details(root)
            self.assertEqual(report[::2], [
                "Fight 1  confirmed "+codes[0], "Sanctuary 1  confirmed",
                "Fight 2  confirmed "+codes[1], "Sanctuary 2  confirmed",
                "Fight 3  confirmed "+codes[2]])
            for ping, line in enumerate(report[1::2],81):
                self.assertIn(f"Median {ping} ms",line)
            # A missing middle recording must leave the last fight in place.
            (root/"Encounter-003.slp").unlink()
            self.assertEqual(details(root)[4],"Fight 2  unconfirmed")
            self.assertEqual(details(root)[8],"Fight 3  confirmed "+codes[2])

    def test_a_visit_or_clean_connection_alone_does_not_confirm_a_room(self):
        from native.diagnostics import details
        from native.report import summaries
        from pathlib import Path
        import tempfile

        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            row = ("netplay summary: mode direct frames 25 secs 1 ping p50 81 p95 90 max 100 "
                   "rollbacks 13 max-rollback 2 stalls 4 desyncs 0 result completed\n")
            visit = ("coop: confirmed game 1 with peer\n"
                     "sanctuary: visit 1 before fight 2 hearts 4\n")
            (root/"output").write_text(visit)
            (root/"port.log").write_text(row*2)
            self.assertEqual(details(root)[2],"Sanctuary 1  unconfirmed")
            (root/"port.log").write_text(row+row.replace("completed","cancelled"))
            self.assertEqual(details(root)[2],"Sanctuary 1  interrupted")
            (root/"output").write_text(visit+"sanctuary: confirmed scene 2 with peer\n")
            (root/"port.log").write_text(row+row.replace("desyncs 0","desyncs 1"))
            self.assertEqual(details(root)[2],"Sanctuary 1  unconfirmed")
            self.assertEqual(summaries(root),[])
            (root/"port.log").write_text(row+"netplay summary: mode direct frames 25\n")
            self.assertEqual(details(root)[2],"Sanctuary 1  incomplete summary")
