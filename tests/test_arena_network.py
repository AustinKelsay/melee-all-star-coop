"""A replay alone cannot establish whether the network simulation ran."""
import json
from pathlib import Path
from tempfile import TemporaryDirectory
import unittest

from arena_network import verify


class NetworkEvidence(unittest.TestCase):
    def setUp(self):
        temp = TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        (self.root / "caps").write_text("CapEff: 0000\nCapBnd: 0000\n")
        self.queue = {
            "kind": "netem", "handle": "8001:", "packets": 0, "drops": 0,
            "options": {"delay": {"delay": .02, "jitter": .003},
                        "loss-random": {"loss": .005}, "seed": 42},
        }
        (self.root / "before.json").write_text(json.dumps([self.queue]))
        self.queue.update(packets=1990, drops=10)
        for peer in ("0", "1"):
            (self.root / peer).mkdir()
            (self.root / peer / "output").write_text(
                "netplay summary: mode direct frames 364 secs 6.067 ping p50 40 p95 44 max 52 "
                "rollbacks 8 max-rollback 3 stalls 2 held-up 0 fell-behind 1 desyncs 0 result completed\n" * 2)

    def check_link(self, profile="regional"):
        (self.root / "after.json").write_text(json.dumps([self.queue]))
        return verify(self.root, profile)

    def test_requires_active_packet_loss(self):
        self.assertIn("10 drops", self.check_link())
        self.queue["drops"] = 0
        with self.assertRaises(ValueError):
            self.check_link()

    def test_rejects_wrong_network(self):
        with self.assertRaises(ValueError):
            self.check_link("rough")
        self.queue["handle"] = "8002:"
        with self.assertRaises(ValueError):
            self.check_link()

    def test_requires_observed_ping_from_both_peers(self):
        path = self.root / "1/output"
        path.write_text(path.read_text().replace("p50 40", "p50 0", 1))
        with self.assertRaises(ValueError):
            self.check_link()

    def test_retry_needs_a_third_measured_match(self):
        self.check_link()
        with self.assertRaises(ValueError):
            verify(self.root, "regional", matches=3)
        for peer in ("0", "1"):
            path = self.root / peer / "output"
            path.write_text(path.read_text() + path.read_text().splitlines(True)[0])
        self.assertIn("10 drops", verify(self.root, "regional", matches=3))

    def test_rejects_retained_capabilities(self):
        (self.root / "caps").write_text("CapEff: 1000\nCapBnd: 1000\n")
        with self.assertRaises(ValueError):
            self.check_link()


class RollbackEvidence(unittest.TestCase):
    def test_prediction_required_across_both_clients(self):
        from arena_network import rollback_evidence
        no = "netplay summary: mode direct frames 500 rollbacks 0 max-rollback 0 stalls 7 desyncs 0 result completed"
        yes = no.replace("rollbacks 0 max-rollback 0", "rollbacks 12 max-rollback 2")
        with self.assertRaises(ValueError):
            rollback_evidence([no, no], 1)
        with self.assertRaises(ValueError):
            rollback_evidence([yes, yes.replace("desyncs 0", "desyncs 1")], 1)
        self.assertIn("12 rollbacks", rollback_evidence([yes, no], 1))
