"""Regression checks for the isolated Linux verification launcher."""
from contextlib import redirect_stdout
import importlib.util
import io
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import patch

script = Path(__file__).resolve().parents[1]/".agents/skills/verify-last-heart/scripts/verify_harness.py"
spec = importlib.util.spec_from_file_location("verify_harness", script)
harness = importlib.util.module_from_spec(spec)
spec.loader.exec_module(harness)


class VerificationSession(unittest.TestCase):
    def setUp(self):
        tmp = self.enterContext(tempfile.TemporaryDirectory())
        self.enterContext(patch.object(harness, "BASE_TMP", Path(tmp)))
        self.enterContext(patch.object(harness, "PY", Path(sys.executable)))
        self.args = SimpleNamespace(run_id="test", port=0)
        self.root = harness.run_dir("test")

    def test_rejects_foreign_or_linked_directories_before_launch(self):
        self.root.mkdir()
        with patch.object(os, "getuid", return_value=os.getuid()+1), patch.object(subprocess, "Popen") as spawn:
            with self.assertRaises(SystemExit):
                harness.cmd_launch(self.args)
            spawn.assert_not_called()
        (self.root/"data").symlink_to(self.root.parent)
        with self.assertRaises(SystemExit):
            harness.cmd_launch(self.args)

    def test_credentials_and_process_identity(self):
        self.root.mkdir(mode=0o755)
        (self.root/"data").mkdir(mode=0o755)
        output = io.StringIO()
        children = []
        popen = subprocess.Popen

        def start(*args, **kwargs):
            self.assertEqual(kwargs["env"]["LAST_HEART_UPDATE_URL"], "")
            child = popen(*args, **kwargs)
            children.append(child)
            return child

        try:
            self.enterContext(patch.dict(os.environ, LAST_HEART_UPDATE_URL="https://example.invalid/latest"))
            with patch.object(subprocess, "Popen", start), redirect_stdout(output):
                harness.cmd_launch(self.args)
            sess = harness.load_session("test")
            for name, mode in ((".", 0o700), ("data", 0o700), ("proof", 0o700),
                               ("session.json", 0o600), ("launcher.log", 0o600)):
                self.assertEqual((self.root/name).stat().st_mode & 0o777, mode)
            self.assertNotIn(sess["token"], output.getvalue())
            self.assertNotIn("token", json.loads(output.getvalue()))
            self.assertNotIn("?token=", output.getvalue())
            self.assertTrue(harness.pid_alive(sess))
            self.assertEqual(sess["marker"], ["--data-dir", str(self.root/"data")])
            for change in (dict(start_time=sess["start_time"]+1), dict(port=1),
                           dict(marker=["--data-dir", str(self.root/"dat")]), dict(uid=os.getuid()+1)):
                with self.subTest(change=change), patch.object(harness, "api_request") as api, \
                        patch.object(harness.signal, "pidfd_send_signal") as send:
                    (self.root/"session.json").write_text(json.dumps(dict(sess, **change)))
                    with self.assertRaises(SystemExit):
                        harness.cmd_cleanup(self.args)
                    api.assert_not_called()
                    send.assert_not_called()
                    self.assertIsNone(children[0].poll())
            (self.root/"session.json").write_text(json.dumps(sess))
            with redirect_stdout(io.StringIO()):
                harness.cmd_cleanup(self.args)
            children[0].wait(timeout=4)
            self.assertFalse((self.root/"session.json").exists())
        finally:
            for child in children:
                if child.poll() is None:
                    child.terminate()
                child.wait(timeout=5)
