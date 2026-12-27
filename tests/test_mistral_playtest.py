from contextlib import redirect_stdout
from io import StringIO
from pathlib import Path
import struct
import tempfile
import unittest
from types import SimpleNamespace
from unittest.mock import Mock, patch

from mistral_playtest import Player, decision, verify_replays, parse_events, result_screen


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

    def test_no_tool_calls(self):
        text = '{"type":"text","part":{"text":"ok"}}'
        self.assertEqual(parse_events(text), "ok")
        for event in ('error', 'tool_use'):
            with self.assertRaises(RuntimeError):
                parse_events(text+'\n{"type":"'+event+'"}')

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
    def replay(color=1, buttons=256):
        # Minimal Slippi event table, Game Start, pre-frame and post-frame.
        events = [bytearray(n) for n in (245, 49, 34)]
        table = bytearray([0x35, 10])
        for code, event in enumerate(events, 0x36):
            event[0] = code
            table.extend(struct.pack(">BH", code, len(event)-1))
        events[0][0x65] = 2
        events[0][0x68] = color
        struct.pack_into(">I", events[1], 45, buttons)
        raw = table + b"".join(events)
        return b"raw[$U#l"+struct.pack(">I", len(raw))+raw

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
