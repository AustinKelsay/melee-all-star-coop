import unittest
from pathlib import Path
from tempfile import TemporaryDirectory

from playtest_sessions import blind_prompt, achieved
from playtest_review import Review


class Blind(unittest.TestCase):
    def test_previous_keys_without_stale_screen_descriptions(self):
        text = blind_prompt("partner", [{"action":"s","seen":"Misread the previous highlight"}])
        self.assertNotIn("Misread",text)
        self.assertIn("Previous keys: s",text)
        self.assertLess(text.index('"seen"'),text.index('"action"'))

    def test_goal_without_hints(self):
        task = blind_prompt("hard", [])
        self.assertIn("Hard", task)
        for hint in ("choose Solo", "Rules", "roster", "press Y", "difficulty row"):
            self.assertNotIn(hint, task)
        self.assertFalse(achieved("hard", "play: settings 13 Very Hard"))
        self.assertTrue(achieved("hard", "continuous: roster solo 13 seed 1 practice 0\nplay: settings 13 Hard curated"))
        self.assertFalse(achieved("trophies", "Last Heart game page 13"))
        self.assertTrue(achieved("trophies", "Last Heart game page 13\nLast Heart live model 2,"))


class Findings(unittest.TestCase):
    def test_history_and_locations(self):
        with TemporaryDirectory() as root:
            a, b = Path(root)/"first", Path(root)/"second"
            a.mkdir()
            b.mkdir()
            for folder, expected in [(a,"new"), (b,"recurring")]:
                report = Review(folder)
                report.flag("roster", "misleading", "medium", "A different description "+folder.name)
                self.assertEqual(report.issues[0]["history"], expected)
                report.write()

    def test_approval_cannot_be_inferred(self):
        from playtest_review import approve
        with TemporaryDirectory() as root:
            folder = Path(root)
            with self.assertRaises(ValueError):
                approve(folder, folder/"approved")
            self.assertFalse((folder/"approved").exists())

    def test_visual_changes_and_animation_mask(self):
        from playtest_review import compare
        still = bytes([255, 0])*240000
        blurred = bytes([128])*480000
        self.assertEqual(compare(still, still, 800, "home"), (0,0))
        changed, loss = compare(still, blurred, 800, "rules")
        self.assertGreater(changed, 90)
        self.assertEqual(loss, 100)
        hero = bytearray(still)
        for y in range(600):
            hero[y*800+400:(y+1)*800] = bytes(400)
        self.assertEqual(compare(still,hero,800,"home"), (0,0))

    def test_report_distinguishes_navigation_from_slow_model(self):
        import json
        from mistral_playtest import MODEL
        from playtest_review import summarize
        with TemporaryDirectory() as root:
            d = Path(root)
            (d/"session.json").write_text(json.dumps(dict(cases=["hard"])))
            (d/"hard").mkdir()
            (d/"hard/report.json").write_text(json.dumps(dict(status="incomplete", model=MODEL,
                error=f"TimeoutExpired Command '{MODEL}' timed out")))
            (d/"hard/inference.jsonl").write_text('{"seconds":1.1,"status":"ok"}\n{"seconds":45,"status":"timeout"}\n')
            self.assertEqual(summarize(d),1)
            self.assertEqual(json.loads((d/"summary.json").read_text())["issues"][0]["source"],"inference")
            self.assertIn("2 requests, 1 timeout", (d/"report.md").read_text())

    def test_incomplete_does_not_disappear(self):
        import json
        from playtest_review import summarize
        with TemporaryDirectory() as root:
            d = Path(root)
            (d/"session.json").write_text(json.dumps(dict(cases=["soak-001","soak-002","tour"])))
            for case in ("soak-001","soak-002"):
                (d/case).mkdir()
                (d/case/"status.json").write_text('{"status":"incomplete","error":"Timeout after 90 seconds"}')
            self.assertEqual(summarize(d), 1)
            issues = json.loads((d/"summary.json").read_text())["issues"]
            self.assertEqual([i["history"] for i in issues], ["new","recurring","new"])
            self.assertIn("0 of 3", (d/"report.md").read_text())

    def test_offline_gate_and_blind_partner_are_distinct(self):
        from playtest_suite import job, GATE
        from playtest_sessions import GOALS
        from types import SimpleNamespace
        self.assertFalse(set(GATE).intersection(GOALS))
        args = SimpleNamespace(live=True, record=False, decisions=12, seconds=240)
        cmd, env, _ = job("partner",Path("trial"),args)
        self.assertIn("tools/playtest_sessions.py",cmd)
        self.assertNotIn("COOP_TEST_PARTNER",env)
        for name in GATE:
            cmd, env, limit = job(name,Path("trial"),args)
            self.assertNotIn("tools/playtest_sessions.py",cmd)
            self.assertLessEqual(limit,450)

    def test_offline_bridge_refuses_rooms(self):
        import asyncio
        import os
        from unittest.mock import patch
        from launcher.home_room import EngineRoom
        with patch.dict(os.environ, LAST_HEART_TEST_OFFLINE="1"):
            for command in (["host","allstar","13","normal"], ["join","XXXX"]):
                with self.assertRaisesRegex(RuntimeError,"Offline"):
                    asyncio.run(EngineRoom().handle(command))

    def test_stall_requires_live_combat_without_frame_progress(self):
        from unittest.mock import Mock, patch
        from mistral_playtest import Player
        game = Mock()
        player = Player(game,None,{})
        game.log.return_value = "slippi: online frame 210 wall 123"
        with patch("mistral_playtest.time.monotonic", side_effect=[1, 20, 22, 50]):
            self.assertFalse(player.finished())
            self.assertFalse(player.finished())
            game.log.return_value += "\nslippi: online frame 240 wall 124"
            self.assertFalse(player.finished())
            with self.assertRaisesRegex(TimeoutError, "stalled"):
                player.finished()
        game.log.return_value += "\ncoop: game 1 port 0 stocks 1"
        self.assertTrue(player.finished())

    def test_option_delta_must_reverse(self):
        from playtest_review import option_issue
        before = bytes(800*600)
        after = bytearray(before)
        for y in range(210,230):
            after[y*800+520:y*800+600] = bytes([255])*80
        self.assertIsNone(option_issue(before,after,before,800))
        self.assertEqual(option_issue(before,before,before,800), "no-effect")
        self.assertEqual(option_issue(before,after,after,800), "restore")

    def test_audits_are_opt_in_bounded_and_resumable(self):
        import json
        from unittest.mock import patch
        from playtest_review import summarize
        with TemporaryDirectory() as root:
            out = Path(root)
            (out/"session.json").write_text('{"cases":["library"]}')
            d = out/"library"
            d.mkdir()
            (d/"status.json").write_text('{"status":"passed"}')
            for i in range(5):
                (d/f"screen{i}.png").touch()
            item = {"screen":2, "kind":"misleading", "note":"Check the Change hint"}
            with patch("playtest_review.audit_group", side_effect=[[item], []]) as inspect:
                self.assertEqual(summarize(out),0)
                inspect.assert_not_called()
                self.assertEqual(summarize(out,enabled=True,limit=1),1)
                self.assertEqual(summarize(out,enabled=True,limit=1),0)
                self.assertEqual(inspect.call_count,2)
                issue, = json.loads((out/"summary.json").read_text())["issues"]
                self.assertEqual(issue["frame"],"library/screen1.png")
                self.assertEqual(issue["source"],"model")
                self.assertIn("Check the Change hint",(out/"report.md").read_text())

    def test_partners_are_checked_from_both_replay_starts(self):
        from test_mistral_playtest import Playtest
        from classic_opener import game_start
        log = "continuous: roster solo 13 seed 4 practice 0\nonline frame 180 wall"
        with TemporaryDirectory() as root:
            room = Path(root)
            for seat in ("0","1"):
                (room/seat).mkdir()
                data = bytearray(Playtest.replay(color=3))
                offset = game_start(data)+0x65+0x24
                data[offset+1] = 1
                (room/seat/"Encounter-001.slp").write_bytes(data)
            self.assertTrue(achieved("partner", log, room))
            data[offset+1] = 3
            (room/"1/Encounter-001.slp").write_bytes(data)
            self.assertFalse(achieved("partner", log, room))

    def test_timeout_consumes_a_call_but_never_presses_a_key(self):
        from types import SimpleNamespace
        import subprocess
        from unittest.mock import Mock, patch
        from playtest_sessions import blind
        with TemporaryDirectory() as tmp:
            game = Mock(out=Path(tmp),end=1e12)
            game.snap.return_value = Path(tmp)/"choice.png"
            game.log.return_value = "Last Heart game page 13\nLast Heart live model 2,"
            replies = [subprocess.TimeoutExpired("opencode",45),'{"action":"f","seen":"Choose trophy"}']
            report = {"requests":0, "observations":[]}
            with patch("playtest_sessions.ask",side_effect=replies),patch("playtest_sessions.time.sleep"):
                blind(game, SimpleNamespace(case="trophies",max_decisions=2),report)
            self.assertEqual(report["requests"],2)
            game.tap.assert_called_once()

    def test_long_fights_get_evidence_without_recording_video(self):
        from unittest.mock import Mock
        from mistral_playtest import Player
        game = Mock()
        player = Player(game,None,{})
        game.log.return_value = "slippi: online frame 1800 wall 222"
        player.finished()
        player.finished()
        game.snap.assert_called_once_with("combat-001800", during=player.steer)

    def test_soak_is_local_unless_enabled(self):
        from playtest_suite import job
        from types import SimpleNamespace
        args = SimpleNamespace(live=False,record=False,decisions=10,seconds=240)
        for index in range(1,5):
            cmd, _, _ = job(f"soak-{index:03}",Path("trial"),args)
            self.assertIn("--scripted",cmd)
            self.assertEqual(int(cmd[cmd.index("--variant")+1]),(index-1)%3)
        args.live=True
        self.assertNotIn("--scripted",job("soak-001",Path("trial"),args)[0])

    def test_opener_tracks_both_sides_and_never_chases_past_the_edge(self):
        from unittest.mock import Mock
        from mistral_playtest import Player
        game = Mock()
        player = Player(game, None, {})
        for x, rival, key in [(26,-5,"a"),(-26,5,"d"),(0,8,"2"),(0,-8,"1"),
                              (65,90,"a"),(-65,-90,"d")]:
            game.log.return_value = f"opener: 90 68 {x} 0 {rival} 0 0 2 14\n"
            player.burst("smash")
            self.assertEqual(game.tap.call_args.args[0],key)
        game.log.return_value = "opener: 93 68 0 0 5 27 0 2 14\n"
        player.burst("jab")
        self.assertEqual(game.tap.call_args.args[0],"h")

    def test_resume_plays_through_queued_pause_frames_before_another_screenshot(self):
        from unittest.mock import Mock
        from mistral_playtest import Player
        player = Player(Mock(), None, {})
        player.finished = Mock(return_value=False)
        player.burst = Mock(side_effect=[15, 21, 30, 45])
        player.opening("jab")
        self.assertEqual(player.burst.call_count, 4)
        player.finished.return_value = True
        player.opening("jab")
        self.assertEqual(player.burst.call_count, 4)

    def test_offstage_recovery_overrides_an_attack_and_uses_remaining_jump_first(self):
        from unittest.mock import Mock
        from mistral_playtest import Player
        game = Mock()
        player = Player(game, None, {})
        game.log.return_value = "opener: 279 68 75 -3 62 0 1 1 29\n"
        player.burst("special")
        self.assertEqual(game.tap.call_args.args[0],"ah")
        game.log.return_value += "opener: 300 68 -81 -26 62 0 1 0 29\n"
        player.burst("jab")
        self.assertEqual(game.tap.call_args.args[0],"dwg")
        game.log.return_value += "opener: 318 68 -68 -4 62 0 1 1 253\n"
        player.burst("special")
        self.assertEqual(game.tap.call_args.args[0],"h")
