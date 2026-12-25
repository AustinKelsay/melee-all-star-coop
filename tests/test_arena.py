"""Tests for the local Arena transition evidence."""
import struct
import unittest

from pathlib import Path
from tempfile import TemporaryDirectory

from arena_replay import check, check_controls, check_peer, compare, frames


def replay(*rows):
    raw = bytearray(b'\x35\x04\x38\x00\x21')
    for frame, port, damage in rows:
        event = bytearray(34)
        struct.pack_into('>BiB', event, 0, 0x38, frame, port)
        struct.pack_into('>f', event, 0x16, damage)
        event[0x21] = 1
        raw.extend(event)
    return b'raw[$U#l' + struct.pack('>I', len(raw)) + raw


class Evidence(unittest.TestCase):
    def test_read_item_type_and_station_positions(self):
        raw = bytearray([0x35, 4, 0x3B, 0, 44])
        for x in (-66, -18):
            event = bytearray(45)
            struct.pack_into('>BiH', event, 0, 0x3B, 12, 8)
            struct.pack_into('>ff', event, 20, x, 32)
            raw.extend(event)
        items = []
        frames(b'raw[$U#l' + struct.pack('>I', len(raw)) + raw, items=items)
        self.assertEqual(items, [(12, 8, -66, 32), (12, 8, -18, 32)])

    def test_rollback_overwrites_model_pad_in_every_slot(self):
        raw = bytearray(b'\x35\x04\x37\x00\x30')
        for port in (1, 2, 3, 2):
            event = bytearray(49)
            struct.pack_into('>BiB', event, 0, 0x37, 3, port)
            struct.pack_into('>fI', event, 41, .5, len(raw))
            raw.extend(event)
        pads = {}
        frames(b'raw[$U#l' + struct.pack('>I', len(raw)) + raw, applied=pads)
        self.assertEqual({p: v[-1] for (_,p),v in pads.items()}, {1:5,2:152,3:103})
        self.assertEqual(pads[3,2][-2], .5)

    def test_rollback_replaces_prediction(self):
        self.assertEqual(frames(replay((0, 1, 7), (0, 1, 81)))[0, 1].damage, 81)

    def test_truncated_data(self):
        with self.assertRaises(ValueError):
            frames(replay((0, 1, 7))[:-1])

    def test_missing_port_or_wrong_start(self):
        rows = [(0, i, d) for i, d in enumerate((37, 81, 0, 0))]
        good = frames(replay(*rows))
        compare(good, good, (37, 81, 0, 0))
        with self.assertRaises(ValueError):
            compare(good, good, (81, 37, 0, 0))
        with self.assertRaises(ValueError):
            compare(good, frames(replay(*rows[:-1])), (37, 81, 0, 0))
        with self.assertRaises(ValueError):
            compare(good, frames(replay(*rows, (0, 0, 99))), (37, 81, 0, 0))

    def test_disconnect_is_not_a_setup_refusal(self):
        log = """setup match arena:ARENA#0:0 stage 28 seed 1234 P1 human char 2 team 0 P2 human char 2 team 0 P3 cpu char 2 team 1 P4 cpu char 20 team 1
online: match starts, local port 0
arena: my game abc ended (winner PROAI#0)
netplay summary: mode direct frames 25 secs 1 desyncs 0 result completed
coop: synthetic first win
coop: next A 37 B 81 hearts 1
setup match arena:ARENA#0:1 stage 8 seed 5678 P1 human char 2 team 0 P2 human char 2 team 0 P3 cpu char 9 team 1 P4 cpu char 7 team 1
MISMATCH, waiting
coop: setup cancelled before play
"""
        with TemporaryDirectory() as name:
            root = Path(name)
            for peer in ("0", "1"):
                d = root / peer
                d.mkdir()
                (d / "output").write_text(log)
                (d / "Encounter-001.slp").write_bytes(replay(*[(0, i, 0) for i in range(4)]))
            with self.assertRaisesRegex(ValueError, "No explicit setup refusal"):
                check(root, "mismatch")
            (root / "1/output").write_text(log + "setup hash: setup differs here, match not started\n")
            self.assertIn("stopped", check(root, "mismatch"))
            (root / "0/output").write_text(log.replace("seed 5678", "seed 1234"))
            with self.assertRaisesRegex(ValueError, "Clients disagree"):
                check(root, "mismatch")

    def test_two_players_must_control_their_own_fighters(self):
        data = bytearray()
        for frame in range(24, 144):
            for port, length in enumerate((5, 8)):
                event = bytearray(41)
                struct.pack_into('>BiB', event, 0, 0x37, frame, port)
                struct.pack_into('>f', event, 25, 1.0 if port else -1.0)
                direction = -1 if frame % 24 < 12 else 1
                if (frame - 27) % 12 < length:
                    struct.pack_into('>f', event, 37, direction)
                data.extend(event)
        raw = bytearray(b'\x35\x07\x37\x00\x28\x38\x00\x21' + data)
        for port, fighter in enumerate((1, 22)):
            event = bytearray(34)
            struct.pack_into('>BiBBB', event, 0, 0x38, 0, port, 0, fighter)
            raw.extend(event)
        controls, horizontal = {}, {}
        states = frames(b'raw[$U#l' + struct.pack('>I', len(raw)) + raw, controls, horizontal=horizontal)
        self.assertEqual((horizontal[24, 0], horizontal[24, 1]), (-1, 1))
        check_controls(states, controls, False)
        with self.assertRaises(ValueError):
            check_controls(states, controls, True)
        with self.assertRaises(ValueError):
            check_controls(states, {(f, p): controls[f, 0] for f, p in controls}, False)

    def test_healing_needs_the_other_players_vote(self):
        log = """arena: link to a member up
online: match starts, local port 0
coop: own bot 9
coop: sent ballot 1 player 0 choice 0 tick 1
coop: received ballot 1 player 1 choice 1
coop: split vote hearts 1
coop: sent ballot 2 player 0 choice 1 tick 1
coop: received ballot 2 player 1 choice 1
online: match starts, local port 0
"""
        check_peer(log, 0, False, False)
        for text in ("received ballot 2", "split vote hearts 1", "own bot 9", "local port 0"):
            with self.subTest(text=text), self.assertRaises(ValueError):
                check_peer(log.replace(text, ""), 0, False, False)


class ConfirmedInputs(unittest.TestCase):
    def test_only_an_explicit_prediction_may_differ(self):
        from arena_replay import compare_inputs
        left = {(i,0): 0.0 for i in range(20)}
        right = {**left, (19,0): 1.0}
        compare_inputs(left, right, {19:18}, {19:19})
        for a,b in [({},{}), ({19:19},{19:19}), ({19:11},{19:19}), ({19:18},{})]:
            with self.assertRaises(ValueError):
                compare_inputs(left, right, a, b)
        with self.assertRaises(ValueError):
            compare_inputs(left, {**right,(8,0): 1}, {19:18}, {19:19})
        with self.assertRaises(ValueError):
            compare_inputs(left, {}, {19:18}, {19:19})


class MilestoneEvidence(unittest.TestCase):
    def test_confirmations_distinguish_separate_visits_from_a_revote(self):
        from arena_replay import verify_confirmations
        with TemporaryDirectory() as directory:
            root = Path(directory)
            for seat in ('0','1'):
                folder = root / seat
                folder.mkdir()
                (folder/'output').write_text(''.join(
                    f"sanctuary: confirmed scene {n} with peer\n" if n in (2,4) else
                    f"coop: confirmed game {n} with peer\n" for n in range(1,6)))
                (folder/'port.log').write_text("coop: stable report\narena: my game CAFE ended\n"*5)
            verify_confirmations(root,5,(2,4))
            with self.assertRaises(ValueError):
                verify_confirmations(root,5,(2,3))
            guest = root/'1/output'
            valid = guest.read_text()
            rows = valid.splitlines(keepends=True)
            rows[1], rows[2] = rows[2], rows[1]
            guest.write_text("".join(rows))
            with self.assertRaises(ValueError):
                verify_confirmations(root,5,(2,4))
            guest.write_text(valid.replace("scene 4","scene 2"))
            with self.assertRaises(ValueError):
                verify_confirmations(root,5,(2,4))

    def test_both_seats_agree_on_the_milestone_bonus_and_receipt(self):
        from full_classic import confirmed_history
        with TemporaryDirectory() as directory:
            root = Path(directory)
            for seat in ('0','1'):
                (root/seat).mkdir()
                (root/seat/'output').write_text(f"client {seat}\n")
            host = root/'0/output'
            guest = root/'1/campaign.log'
            rows = ("challenge: game 1 Stand Together earned hearts 3 total 1\n"
                    "coop: next A 0 B 8 hearts 2\nthemed: game 5 Balloon Club level 3\n")
            host.write_text(rows)
            guest.write_bytes(rows.replace("\n","\r\n").encode())
            self.assertEqual(confirmed_history(root), rows)
            for changed in ("earned","hearts 2","level 3"):
                guest.write_text(rows.replace(changed, "wrong"))
                with self.assertRaises(ValueError):
                    confirmed_history(root)
