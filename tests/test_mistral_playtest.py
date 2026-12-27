from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import json
import subprocess
import struct
import tempfile
import unittest
from types import SimpleNamespace
from unittest.mock import Mock, patch

from mistral_playtest import Player, decision, verify_replays, ask, result_screen


class Playtest(unittest.TestCase):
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
                player.choose(label,"Pick an attack",("jab","special","smash"))
                prompt = ask.call_args.args[1]
                self.assertNotIn(args.focus, prompt)
                if label in ("battle","fight"):
                    self.assertIn("No key labels are needed", prompt)
                    self.assertIn("recovery", prompt)
                    self.assertNotIn("Visible shortcut", prompt)
                else:
                    self.assertIn("Visible shortcut", prompt)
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
        from mistral_playtest import battle_ready
        self.assertFalse(battle_ready("continuous: home\nLast Heart game page 5\n"))
        log = "opener: 0 68 0 0 -20 12 0 2 14\n"
        self.assertFalse(battle_ready(log))
        log += "opener: 48 68 0 0 -10 0 0 2"
        self.assertFalse(battle_ready(log))
        self.assertTrue(battle_ready(log+" 14\nother output\n"))

    def test_recovery_does_not_count_as_the_requested_combat_special(self):
        with tempfile.TemporaryDirectory() as tmp:
            room = Path(tmp)
            for seat in ("0","1"):
                (room/seat).mkdir()
                (room/seat/"Encounter-001.slp").write_bytes(self.replay(buttons=512, stick=(-.7,.7)))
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
