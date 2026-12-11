"""Tests for the local Arena transition evidence."""
import struct
import unittest

from pathlib import Path
from tempfile import TemporaryDirectory

from arena_replay import check, compare, frames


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
