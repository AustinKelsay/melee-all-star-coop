import asyncio
import tempfile
import unittest
from pathlib import Path
from unittest.mock import Mock, patch

from native.preflight import adapter, check_udp, PeerCheck, local_checks
from native.diagnostics import Session, export


class Checks(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)

    def test_adapter_only_reports_presence(self):
        self.assertEqual(adapter(self.root), 'absent')
        device = self.root / 'usb'
        device.mkdir()
        (device/'idVendor').write_text('057e\n')
        (device/'idProduct').write_text('0337\n')
        self.assertEqual(adapter(self.root), 'visible')

    def test_bad_disc_stops_before_downloading_and_exports_no_paths(self):
        private = self.root/'secret account.iso'
        private.write_bytes(b'wrong')
        stamp = self.root/'.local/host/native.version'
        stamp.parent.mkdir(parents=True)
        stamp.write_text('a'*24)
        setup = Mock()
        with self.assertRaisesRegex(ValueError, 'Disc'), patch('builtins.print'):
            with Session(self.root, 'join') as run:
                local_checks(run, private, 'a'*24, setup)
        setup.assert_not_called()
        report = export(self.root, 'join', self.root/'report.txt').read_text()
        self.assertIn('Failed during Disc verification', report)
        self.assertNotIn('secret', report)
        self.assertNotIn(str(self.root), report)

    def test_wrong_build_never_touches_the_disc_or_download(self):
        stamp = self.root/'.local/host/native.version'
        stamp.parent.mkdir(parents=True)
        stamp.write_text('b'*24)
        with self.assertRaisesRegex(ValueError, 'build mismatch'):
            with Session(self.root, 'host') as run:
                local_checks(run, self.root/'missing.iso', 'a'*24)
        report = export(self.root, 'host', self.root/'report.txt').read_text()
        self.assertIn('Failed during Campaign build', report)

    def test_windows_port_conflict_releases_other_sockets(self):
        import socket
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as busy:
            busy.bind(('127.0.0.1', 0))
            port = busy.getsockname()[1]
            with patch('native.preflight.sys.platform', 'win32'), patch('native.preflight.routes', return_value=[(0, port)]):
                with self.assertRaises(OSError):
                    check_udp(1)
                busy.close()
                check_udp(1)

    def test_shareable_report_uses_only_structured_fields(self):
        folder = self.root/'.local/arena/play.abcdefg1/0'
        folder.mkdir(parents=True)
        secret = 'HOST.xyz.01.private 203.0.113.17 user@example.com C:/Users/Player/Disc.iso'
        (folder/'port.log').write_text(secret+'\nnetplay summary: mode direct frames 319 secs 5.316 ping p50 81 p95 86 max 89 rollbacks 11 max-rollback 6 stalls 5 held-up 0 fell-behind 0 desyncs 1 result completed\n')
        (folder/'output').write_text('play: local GC port 4\nplay: screen 2 ballot 0\n'+secret)
        with Session(self.root, 'host') as run:
            run.mark('game', folder=folder, rtt=85, practice=True, classic='13-hard-33811')
        target = export(self.root, 'host', self.root/'report.txt')
        text = target.read_text()
        for word in secret.split():
            self.assertNotIn(word, text)
        for field in ('Classic  13-hard-33811', 'Last screen  Fight', 'port 4', '81 ms', '6 frames', 'desyncs 1', '85 ms', 'unconfirmed'):
            self.assertIn(field, text)
        # A subsequent failed run must not inherit the previous game.
        with self.assertRaises(ValueError):
            with Session(self.root, 'host') as run:
                run.mark('invite', classic=secret)
                raise ValueError(secret)
        text = export(self.root, 'host', target).read_text()
        self.assertNotIn('81 ms', text)
        self.assertNotIn('HOST.xyz', text)
        self.assertIn('Failed', text)


class Probe(unittest.IsolatedAsyncioTestCase):
    async def test_retries_a_lost_probe_and_rejects_stale_echo(self):
        requests = []
        def send(packet):
            requests.append(packet)
            if len(requests) == 2:
                peer.receive(requests[0])
                self.assertFalse(host.echo.is_set())
                peer.receive(packet)
        host = PeerCheck(send)
        peer = PeerCheck(host.receive)
        await host.measure(asyncio.Event(), interval=.01, attempts=3)
        self.assertEqual(len(requests), 2)
        self.assertNotEqual(*requests)
        self.assertFalse(host.receive(b'\x01real packet'))

    async def test_unresponsive_peer_never_starts(self):
        with self.assertRaisesRegex(ValueError, 'round trip'):
            await PeerCheck(lambda _: None).measure(asyncio.Event(), interval=.005, attempts=2)
