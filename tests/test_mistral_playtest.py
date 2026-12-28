from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import json
import subprocess
import struct
import tempfile
from threading import Event
from concurrent.futures import ThreadPoolExecutor
import unittest
from types import SimpleNamespace
from unittest.mock import Mock, patch

from mistral_playtest import Game, Player, decision, verify_replays, ask, result_screen


class Playtest(unittest.TestCase):
    def test_live_capture_keeps_steering_until_results(self):
        for checkpoint in (False, True):
            with self.subTest(checkpoint=checkpoint), tempfile.TemporaryDirectory() as tmp:
                game = Mock(out=Path(tmp), end=1e12)
                game.snap = Game.snap.__get__(game)
                game.log.return_value = "online frame 1800 wall 1\nopener: 600 68 60 0 63 0 0 2 14\n"
                player = Player(game, SimpleNamespace(max_decisions=10, scripted=False, focus=""),
                                {"requests":0, "observations":[]})
                player.history = ["jab"]
                steered = Event()

                def move(*args, **kwargs):
                    game.log.return_value += "coop: game 1 port 0 stocks 0\n"
                    steered.set()

                game.tap.side_effect = move
                with patch("mistral_playtest.subprocess.run", side_effect=lambda *a, **kw: steered.wait(1)), \
                        patch("mistral_playtest.ask", return_value="{}"), ThreadPoolExecutor(1) as pool:
                    if checkpoint:
                        player.finished()
                    else:
                        player.choose("fight", "Attack", ("jab",), pool=pool)
                game.tap.assert_called_once_with("a", .08, combat=True)
                self.assertEqual(player.history, ["jab"])

    def test_rules_capture_waits_for_draws_after_the_latest_page_change(self):
        from mistral_playtest import menu_settled
        log = ("Last Heart game page 2\n[frame 300] gx sources: draws\n[frame 360] gx sources: draws\n"
               "Last Heart game page 4\nLast Heart game page 2\n[frame 480] gx sources: draws\n")
        self.assertFalse(menu_settled(log, "Last Heart game page 2"))
        log += "[frame 540] gx sources: draws\n"
        self.assertTrue(menu_settled(log, "Last Heart game page 2"))
        self.assertFalse(menu_settled(log, "play: game coin "))

    def test_no_attack_still_fails_without_an_opening_stock_loss(self):
        with patch("mistral_playtest.replay_pair") as pair:
            for last,stocks in ((221,(1,1)), (221,(0,0)), (480,(1,0))):
                states = {(f,p):SimpleNamespace(stocks=1 if f<last else stocks[p//2],damage=0)
                          for f in range(last+1) for p in (0,2)}
                inputs = {(f,0):(1,0,0,0,0,0) for f in range(last+1)}
                pair.return_value = ((31,5,2,3),states,inputs)
                with self.assertRaisesRegex(ValueError,"No selected combat"):
                    verify_replays(Path("room"),20,2,["smash"],allow_early_ko=True)

    def test_opening_ko_can_verify_the_result_without_claiming_an_attack(self):
        with patch("mistral_playtest.replay_pair") as pair:
            for last, loser in ((197,0), (221,2)):
                with self.subTest(loser=loser):
                    states = {(f,p):SimpleNamespace(stocks=int(f<last or p!=loser),damage=0)
                              for f in range(last+1) for p in (0,2)}
                    inputs = {(f,0):(1,0,0,0,0,0) for f in range(last+1)}
                    pair.return_value = ((31,5,2,3),states,inputs)
                    args = (Path("room"),20,2,["smash"])
                    result = verify_replays(*args, allow_early_ko=True)
                    self.assertFalse(result["attack_verified"])
                    self.assertEqual(result["end_stocks"], int(loser!=0))
                    with self.assertRaisesRegex(ValueError,"No selected combat"):
                        verify_replays(*args)
                    inputs[10,0] = (0,0,0,0,0,256)
                    with self.assertRaises(ValueError):
                        verify_replays(*args, allow_early_ko=True)
                    del inputs[10,0]
                    with self.assertRaises(ValueError):
                        verify_replays(*args, allow_early_ko=True)

    def test_reissue_a_missed_jump_after_hitstun_only_while_available(self):
        game = Mock()
        game.log.return_value = ""
        player = Player(game, None, {})
        player.fighter = 20
        # On frame 2661 the jump just began. Its first sample was still
        # below the last falling sample from three frames earlier.
        for frame, jumps, motion, y, key in [(2646,1,38,-46,"dh"), (2652,1,29,-61,"dh"),
                                             (2658,1,29,-77,"dh"), (2661,0,27,-79,"d"),
                                             (2664,0,27,-68,"d")]:
            game.log.return_value += f"opener: {frame} 56 -96 {y} 0 0 1 {jumps} {motion}\n"
            player.burst("jab")
            self.assertEqual(game.tap.call_args.args[0], key)

    def test_continue_the_double_jump_then_recover_before_falling_past_the_lip(self):
        game = Mock()
        player = Player(game, None, {})
        for fighter in (20, 2):
            player.fighter = fighter
            # A rising jump far below the left edge, a distant descent on
            # the right, and a low jump reaching its apex outside the lip.
            for edge, x, last, y, motion, key in [(56,-91,-79,-65,27,"d"),
                                                  (87.75,191,27,18,32,"awg"),
                                                  (71,-149.63,33.04,29.81,27,"dg" if fighter==20 else "dwg"),
                                                  (71,198,36.9,32.6,27,"ag" if fighter==20 else "awg"),
                                                  (56,-95,-15,-16,28,"dwg"),
                                                  (56,-97,-22,-13,28,"d"),
                                                  (56,-95,68,59,32,"d")]:
                with self.subTest(fighter=fighter, y=y):
                    game.log.return_value = (f"opener: 330 {edge} {x} {last} 0 0 1 0 {motion}\n"
                                             f"opener: 333 {edge} {x} {y} 0 0 1 0 {motion}\n")
                    player.burst("smash")
                    self.assertEqual(game.tap.call_args.args[0], key)

    def test_read_outfit_fraction_and_reject_shortcut_number(self):
        with redirect_stdout(StringIO()), tempfile.TemporaryDirectory() as tmp, patch("mistral_playtest.ask") as ask:
            game = Mock(out=Path(tmp), end=1e12)
            game.snap.return_value = Path(tmp)/"return.png"
            player = Player(game, SimpleNamespace(scripted=False, max_decisions=2, focus=""),
                            {"requests":0, "observations":[]})
            ask.side_effect = ['{"action":"fight","seen":"Red","color":1}',
                               '{"action":"fight","seen":"Red","color":2}']
            item = player.choose("return","Read P1 Color",("fight","start"),read_color=True)
            self.assertEqual(item["color"],2)
            self.assertEqual(player.history, ["fight"])
            for call in ask.call_args_list:
                self.assertIn("fraction X / Y immediately after the word Color", call.args[1])
                self.assertIn("Ignore the boxed keyboard shortcuts", call.args[1])

    def test_falco_uses_side_special_high_and_wide_on_both_sides(self):
        game = Mock()
        player = Player(game, None, {})
        player.fighter = 20
        for x, y, motion, key in [(-170.64,23.81,27,"dg"), (162.74,34.34,27,"ag"),
                                  (-115,23.81,27,"d"), (152,5,29,"awg")]:
            game.log.return_value = (f"opener: 60 71 {x} {y-1} 0 0 1 0 {motion}\n"
                                     f"opener: 63 71 {x} {y} 0 0 1 0 {motion}\n")
            player.burst("jab")
            self.assertEqual(game.tap.call_args.args[0],key)
            self.assertFalse(player.attack_sent)
        game.log.return_value = "opener: 90 71 150 24 0 0 1 0 350\n"
        player.burst("jab")
        self.assertEqual(game.tap.call_args.args[0],"a")

    def test_brake_before_an_outward_jump_attack_or_chase(self):
        game = Mock()
        player = Player(game, None, {})
        for fighter, previous, current, key in [
                (2, "525 69.25 29.99 -8.02 61 30 0 2 20", "528 69.25 36.09 -7.01 59 33 0 2 20", "a"),
                (2, "174 71 -39.32 -1 -57 0 0 2 20", "177 71 -45.74 0 -64 0 0 2 20", "d"),
                (20, "606 68.4 -41.95 1.9 -47 0 1 1 25", "609 68.4 -46.93 6.58 -45 0 1 1 25", "d"),
                (20, "168 69 -52 33 -80 20 1 1 29", "171 69 -54.77 32 -81 24 1 1 29", "d"),
                (20, "606 68 -50 1 -44 0 1 1 25", "609 68 -46 6 -45 0 1 1 25", "f")]:
            with self.subTest(current=current):
                game.log.return_value = f"opener: {previous}\nopener: {current}\n"
                player.fighter = fighter
                player.burst("jab")
                self.assertEqual(game.tap.call_args.args[0], key)

    def test_brake_inward_drift_below_the_lip_during_double_jump(self):
        game = Mock()
        player = Player(game, None, {})
        for fighter, x, key in [(20,-74.89,"a"),(2,74.89,"d")]:
            player.fighter = fighter
            game.log.return_value = (f"opener: 654 68.4 {x*1.04} -70 0 0 1 0 28\n"
                                     f"opener: 657 68.4 {x} -59 0 0 1 0 28\n")
            player.burst("jab")
            self.assertEqual(game.tap.call_args.args[0], key)

    def test_recover_before_fast_descent_carries_falco_under_battlefield(self):
        game = Mock()
        player = Player(game, None, {})
        player.fighter = 20
        for sign, inward in [(1,"a"),(-1,"d")]:
            for frame, x, y, last_y, key in [
                    (921,90.31,58.14,62.32,inward),
                    (930,83.02,36.23,45.05,"wg"),
                    (936,78.06,17.63,26.93,"wg"),
                    (942,73.12,-0.97,8.33,"wg"),
                    (942,73.12,-0.97,-0.97,inward),
                    (942,73.12,5.0,5.3,inward)]:
                with self.subTest(sign=sign, frame=frame, last_y=last_y):
                    game.log.return_value = (
                        f"opener: {frame-3} 68.4 {sign*(x+2.45)} {last_y} 30 0 1 0 28\n"
                        f"opener: {frame} 68.4 {sign*x} {y} 30 0 1 0 28\n")
                    player.burst("smash")
                    self.assertEqual(game.tap.call_args.args[0], key)
                    self.assertFalse(player.attack_sent)

    def test_fox_jumps_clear_of_the_underside_after_thawing(self):
        game = Mock()
        player = Player(game, None, {})
        player.fighter = 2
        for sign, outward in [(1,"d"),(-1,"a")]:
            game.log.return_value = f"opener: 3348 68.4 {sign*75.39} -27.3 24 0 1 1 325\n"
            player.burst("jab")
            self.assertEqual(game.tap.call_args.args[0], "h")
            game.log.return_value += (
                f"opener: 3351 68.4 {sign*75.39} -35.7 24 0 1 1 325\n"
                f"opener: 3354 68.4 {sign*72.51} -30.18 24 0 1 1 326\n")
            player.burst("jab")
            self.assertEqual(game.tap.call_args.args[0], outward+"h")

    def test_aim_above_the_lip_before_launch_input_locks(self):
        # On Battlefield the last change at frame 1266 reached the pad
        # at 1277, three frames after launch. Hold the diagonal throughout.
        game = Mock()
        player = Player(game, None, {})
        player.fighter = 2
        for sign, key in [(-1, "dw"), (1, "aw")]:
            for frame, x, y in [(1233,114.46,-7.32), (1257,106.25,-8.31),
                                (1266,105.99,-10.47), (1272,105.99,-12.58)]:
                game.log.return_value = f"opener: {frame} 68.4 {sign*x} {y} 0 0 1 0 354\n"
                player.burst("smash")
                self.assertEqual(game.tap.call_args.args[0], key)

    def test_slow_up_b_keeps_the_stick_held_through_the_launch_frame(self):
        # Kongo Jungle. The previous timed key release hit frame 2075.
        for fighter in (2,20):
            game = Mock()
            player = Player(game, None, {})
            player.fighter = fighter
            player.scene = 7
            game.log.return_value = "opener: 2040 71 201.18 15.21 12 0 1 0 354\n"

            def hold(key, duration, *, combat, until):
                self.assertEqual(key, "a")
                for elapsed, frame, motion in [(1.22,2073,354),(1.37,2076,356)]:
                    game.log.return_value += f"opener: {frame} 71 195.75 10 8 0 1 0 {motion}\n"
                    if (duration is not None and elapsed>=duration) or until():
                        self.assertEqual(frame,2076)
                        return
                self.fail("held through launch")

            game.tap.side_effect = hold
            player.burst("jab")
            game.tap.assert_called_once()

    def test_charge_stops_on_results_even_if_the_last_position_is_stale(self):
        game = Mock()
        player = Player(game, None, {})
        player.fighter = 2
        game.log.return_value = "opener: 2040 71 201 15 12 0 1 0 354\n"
        player.burst("jab")
        stop = game.tap.call_args.kwargs["until"]
        game.log.return_value += "coop: game 1 port 0 stocks 1\n"
        self.assertTrue(stop())

    def test_charge_tracks_changes_and_detects_stalled_frames_without_nested_captures(self):
        game = Mock()
        player = Player(game, None, {})
        player.fighter = 2
        game.log.return_value = "online frame 1800 wall 3\nopener: 1248 68.4 90 -2 35 0 1 0 354\n"
        player.burst("jab")
        stop = game.tap.call_args.kwargs["until"]
        with patch("mistral_playtest.time.monotonic", side_effect=[1,3,27]):
            self.assertFalse(stop())
            game.log.return_value += "opener: 1272 68.4 81 -4 34 0 1 0 354\n"
            self.assertTrue(stop())
            with self.assertRaisesRegex(TimeoutError,"Combat stalled"):
                stop()
        game.snap.assert_not_called()

    def test_fire_charge_aims_at_the_lip_until_launch(self):
        game = Mock()
        player = Player(game, None, {})
        player.fighter = 20
        # Kongo Jungle charge that touched ground, deep Dream Land charge,
        # then a low charge tucked under the right edge.
        for x, y, motion, key in [(-49,0,353,"d"),(158,-15,354,"a"),
                                  (-112.66,-4.08,354,"d"),
                                  (110,-39,354,"aw"),(78,-45,354,"w"),
                                  (60,-51,354,"dw"),(-108,-28,354,"dw")]:
            with self.subTest(x=x,y=y):
                game.log.return_value = f"opener: 930 77 {x} {y} -100 0 1 0 {motion}\n"
                player.burst("jab")
                self.assertEqual(game.tap.call_args.args[0], key)
                stop = game.tap.call_args.kwargs["until"]
                self.assertFalse(stop())
                game.log.return_value += "opener: 942 77 80 -5 -100 0 1 0 356\n"
                self.assertTrue(stop())

    def test_do_not_attack_under_stage_or_jab_at_a_distant_rival(self):
        game = Mock()
        player = Player(game, None, {})
        player.fighter = 2
        for sample in ("65 -43 63 0 1 0 29", "0 2 3 45 1 1 29", "0 40 3 0 0 2 14"):
            game.log.return_value = f"opener: 132 77 {sample}\n"
            player.burst("jab")
            self.assertNotIn("f",game.tap.call_args.args[0])
            if sample.startswith("65"):
                self.assertEqual(game.tap.call_args.args[0],"dwg")

    def test_quoted_combat_readings_are_recorded_as_integers(self):
        for p1, cpu in [("25","61"), ("13","17"), ("0",999), (0,"999")]:
            item = decision(json.dumps(dict(action="jab", p1=p1, cpu=cpu)), ("jab",), combat=True)
            self.assertEqual((item["p1"],item["cpu"]), (int(p1),int(cpu)))
            self.assertEqual(item["seen"], f"P1 {p1}%, CPU {cpu}%")
        for bad in ("", "00", "-1", "1.0", "42%", "25 ", "1000", "０", "0;quit"):
            with self.assertRaises(ValueError):
                decision(json.dumps(dict(action="jab", p1=bad, cpu=0)), ("jab",), combat=True)

    def test_combat_reports_only_individual_meters(self):
        item = decision('{"action":"jab","p1":23,"cpu":0}', ("jab",), combat=True)
        self.assertEqual(item["seen"], "P1 23%, CPU 0%")
        self.assertEqual(decision('{"action":"blocked","p1":null,"cpu":null}', ("jab",),
                                  combat=True)["seen"], "P1 unknown, CPU unknown")
        # The real paused image was answered with jab and two missing meters.
        with self.assertRaisesRegex(ValueError, "neither damage meter"):
            decision('{"action":"jab","p1":null,"cpu":null}', ("jab",), combat=True)
        for reply in ('{"action":"jab","p1":false,"cpu":0}',
                      '{"action":"jab","p1":23,"cpu":1000}',
                      '{"action":"jab","seen":"CPU close"}'):
            with self.assertRaises(ValueError):
                decision(reply, ("jab",), combat=True)

    def test_only_permitted_buttons(self):
        self.assertEqual(decision('{"action":"next","seen":"Fighter ready"}', ("next",))["action"], "next")
        for reply in ('{"action":"start","seen":"wrong page"}', '{"action":"next","key":"p","seen":"ok"}',
                      '{"action":"next","seen":""}', '["next"]', '{"action":"next;quit","seen":"ok"}'):
            with self.subTest(reply=reply), self.assertRaises(ValueError):
                decision(reply, ("next",))

    def test_visible_capitalization(self):
        self.assertEqual(decision('{"action":"Rules","seen":"Y Rules"}', ("rules",))["action"], "rules")

    def test_read_the_visible_color(self):
        for val in ('false', '1', '8', '"2"'):
            with self.assertRaises(ValueError):
                decision('{"action":"jab","seen":"Fox","color":'+val+'}', ("jab",), read_color=True)
        self.assertEqual(decision('{"action":"jab","seen":"Fox","color":3}', ("jab",), read_color=True)["color"], 3)

    def test_a_win_can_open_sanctuary(self):
        self.assertEqual(result_screen("play: screen 3 ballot 1"), "win")
        self.assertEqual(result_screen("sanctuary: visit 1 before fight 2 hearts 3"), "win")
        self.assertEqual(result_screen("coop: defeat\nplay: screen 5 ballot 1"), "loss")
        self.assertIsNone(result_screen("play: screen 2 ballot 0"))

    def test_only_one_private_image_request(self):
        with tempfile.TemporaryDirectory() as tmp, patch("mistral_playtest.Path.home", return_value=Path(tmp)), \
                patch("mistral_playtest.subprocess.check_output", return_value=b"image"), \
                patch("mistral_playtest.http.client.HTTPConnection") as client:
            config = Path(tmp)/".config/opencode/opencode.json"
            config.parent.mkdir(parents=True)
            opts = {"baseURL":"http://spark.example.ts.net:1234/v1","apiKey":"test-only"}
            config.write_text(json.dumps({"provider":{"tailnet-spark":{"options":opts}}}))
            frame = Path(tmp)/"menu.png"
            conn = client.return_value
            resp = conn.getresponse.return_value
            resp.status = 200
            msg = {"content":"ok"}
            def reply():
                resp.read.return_value = json.dumps({"choices":[{"finish_reason":"stop","message":msg}]}).encode()
                return ask(frame, "One button", 15)
            self.assertEqual(reply(), "ok")
            self.assertEqual(conn.request.call_args.args[:2], ("POST","/v1/chat/completions"))
            payload = json.loads(conn.request.call_args.kwargs["body"])
            self.assertEqual(payload["model"], "mistral-5-nano")
            self.assertEqual(payload["reasoning_effort"], "none")
            self.assertNotIn("tools", payload)
            self.assertLessEqual(payload["max_tokens"], 256)
            self.assertNotIn(tmp, str(payload))
            msg["tool_calls"] = [{"id":"unexpected"}]
            with self.assertRaises(ValueError):
                reply()
            conn.getresponse.side_effect = TimeoutError()
            with self.assertRaises(subprocess.TimeoutExpired):
                reply()
            self.assertEqual(conn.close.call_count,3)
            log = (Path(tmp)/"inference.jsonl").read_text()
            self.assertIn("timeout",log)
            self.assertNotIn("test-only",log)

    def test_outfit_focus_only_after_picking(self):
        with redirect_stdout(StringIO()), tempfile.TemporaryDirectory() as tmp, patch("mistral_playtest.ask") as ask:
            game = Mock(out=Path(tmp), end=1e12)
            game.snap.return_value = Path(tmp)/"shot.png"
            args = SimpleNamespace(scripted=False, max_decisions=5, focus="Watch color selection")
            player = Player(game,args,{"requests":0,"observations":[]})
            ask.return_value = '{"action":"jab","seen":"P1 in battle"}'
            for label in ("home","roster","battle","fight"):
                if label in ("battle","fight"):
                    ask.return_value = '{"action":"jab","p1":23,"cpu":0}'
                player.choose(label,"Pick an attack",("jab","special","smash"))
                prompt = ask.call_args.args[1]
                self.assertNotIn(args.focus, prompt)
                if label in ("battle","fight"):
                    self.assertIn("No key labels are needed", prompt)
                    self.assertIn("recovery", prompt)
                    self.assertIn("bottom", prompt)
                    self.assertIn("objective", prompt)
                    self.assertIn("off-screen", prompt)
                    self.assertIn("airborne", prompt)
                    self.assertIn("when in range", prompt)
                    self.assertNotIn("Describe fighter positions", prompt)
                    self.assertNotIn("Visible shortcut", prompt)
                else:
                    self.assertIn("Visible shortcut", prompt)
            ask.return_value = '{"action":"jab","seen":"P1 picked"}'
            player.choose("picked","Inspect P1",("jab",))
            self.assertIn(args.focus, ask.call_args.args[1])

    def test_retry_consumes_budget_and_cannot_press_keys(self):
        with redirect_stdout(StringIO()), tempfile.TemporaryDirectory() as tmp, patch("mistral_playtest.ask", return_value="malformed") as ask:
            game = Mock(out=Path(tmp), end=1e12)
            game.snap.return_value = Path(tmp)/"shot.png"
            args = SimpleNamespace(scripted=False, max_decisions=1, focus="")
            player = Player(game, args, {"requests": 0, "observations": []})
            with self.assertRaisesRegex(RuntimeError, "Decision limit"):
                player.choose("home", "Select Solo", ("solo",))
            ask.assert_called_once()
            game.tap.assert_not_called()

    def test_blocked_is_not_an_instruction_to_start(self):
        with redirect_stdout(StringIO()), tempfile.TemporaryDirectory() as tmp, patch("mistral_playtest.ask") as ask:
            ask.return_value = '{"action":"blocked","seen":"Fight unavailable","color":2}'
            game = Mock(out=Path(tmp), end=1e12)
            game.snap.return_value = Path(tmp)/"shot.png"
            args = SimpleNamespace(scripted=False, max_decisions=10, focus="")
            player = Player(game, args, {"requests": 0, "observations": []})
            with self.assertRaisesRegex(RuntimeError, "Model blocked"):
                player.choose("return", "Pick an opener", ("jab",), read_color=True)
            ask.assert_called_once()
            game.tap.assert_not_called()

    @staticmethod
    def replay(color=1, buttons=256, stick=(0.,0.)):
        # Minimal Slippi event table, Game Start, pre-frame and post-frame.
        events = [bytearray(n) for n in (245, 49, 34)]
        table = bytearray([0x35, 10])
        for code, event in enumerate(events, 0x36):
            event[0] = code
            table.extend(struct.pack(">BH", code, len(event)-1))
        events[0][0x65] = 2
        events[0][0x68] = color
        struct.pack_into(">ff", events[1], 25, *stick)
        struct.pack_into(">I", events[1], 45, buttons)
        raw = table + b"".join(events)
        return b"raw[$U#l"+struct.pack(">I", len(raw))+raw

    def test_first_battle_image_waits_for_go_to_clear_and_a_complete_sample(self):
        from mistral_playtest import battle_ready, opener_sample
        self.assertFalse(battle_ready("continuous: home\nLast Heart game page 5\n"))
        log = "opener: 0 68 0 0 -20 12 0 2 14\n"
        self.assertFalse(battle_ready(log))
        log += "opener: 48 68 0 0 -10 0 0 2"
        self.assertFalse(battle_ready(log))
        self.assertIsNone(opener_sample(log, previous=True))
        self.assertEqual(opener_sample(log+" 14\nother output\nopener: 51", previous=True)[0], 0)
        self.assertTrue(battle_ready(log+" 14\nother output\n"))

    def test_recovery_does_not_count_as_the_requested_combat_special(self):
        with tempfile.TemporaryDirectory() as tmp:
            room = Path(tmp)
            for seat in ("0","1"):
                (room/seat).mkdir()
                (room/seat/"Encounter-001.slp").write_bytes(self.replay(buttons=512, stick=(-.7,.7)))
            with self.assertRaisesRegex(ValueError, "No selected combat input"):
                verify_replays(room, 2, 2, ["special"])
            for seat in ("0","1"):
                (room/seat/"Encounter-001.slp").write_bytes(self.replay(buttons=512, stick=(-1,0)))
            with self.assertRaisesRegex(ValueError, "No selected combat input"):
                verify_replays(room, 2, 2, ["special"])

    def test_both_seats_must_match_fighter_outfit_and_applied_input(self):
        with tempfile.TemporaryDirectory() as tmp:
            room = Path(tmp)
            for seat in ("0", "1"):
                (room/seat).mkdir()
                (room/seat/"Encounter-001.slp").write_bytes(self.replay())
            result = verify_replays(room, 2, 2, ["jab"])
            self.assertEqual((result["fighter"], result["color"]), ("Fox", 2))
            for wrong in [(20, 2, ["jab"]), (2, 3, ["jab"]), (2, 2, ["special"])]:
                with self.assertRaises(ValueError):
                    verify_replays(room, *wrong)
            for different in (self.replay(color=0), self.replay(buttons=0)):
                (room/"1/Encounter-001.slp").write_bytes(different)
                with self.assertRaises(ValueError):
                    verify_replays(room, 2, 2, ["jab"])
