"""Offline model installation tests use a tiny local archive and no game data."""
import hashlib
import json
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import zipfile

from native import pro_ai


def digest(data):
    return hashlib.sha256(data).hexdigest()


class OfflineModels(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.base = Path(tmp.name)
        self.archive = self.base / "models.zip"
        self.runtime = self.base / "runtime"
        self.runtime.write_bytes(b"linux")
        self.install = self.base / "verified"
        model = b"fixture"
        entries = [dict(file=name, sha256=digest(model), size=len(model))
                   for name in (*pro_ai.BUNDLED, "extra.onnx")]
        catalog = json.dumps(dict(models=entries)).encode()
        with zipfile.ZipFile(self.archive, "w") as z:
            z.writestr(pro_ai.RELEASE + "/ProAI/catalog.json", catalog)
            for name in pro_ai.BUNDLED:
                z.writestr(pro_ai.RELEASE + "/ProAI/" + name, model)
        checks = patch.multiple(pro_ai, LINUX=digest(b"linux"), DLL=digest(b"windows"),
                                CATALOG=digest(catalog), WINDOWS=digest(self.archive.read_bytes()))
        checks.start()
        self.addCleanup(checks.stop)

    def test_extract_checked_files_only_and_reject_unverified_inputs(self):
        pro_ai.prepare(self.install, self.archive, self.runtime)
        pro_ai.check(self.install)
        models = self.install / "ProAI"
        self.assertEqual({p.name for p in models.iterdir()}, {"catalog.json", *pro_ai.BUNDLED})
        for bad in (self.runtime, self.archive):
            old = bad.read_bytes()
            bad.write_bytes(b"wrong")
            with self.assertRaises(ValueError):
                pro_ai.prepare(self.install, self.archive, self.runtime)
            pro_ai.check(self.install)
            bad.write_bytes(old)

    def test_refuse_missing_corrupt_or_extra_policies_on_both_platforms(self):
        pro_ai.prepare(self.install, self.archive, self.runtime)
        (self.install / "onnxruntime.dll").write_bytes(b"windows")
        models = self.install / "ProAI"
        for win in (False, True):
            pro_ai.check(self.install, windows=win)
            for file in (models / pro_ai.BUNDLED[0], models / "catalog.json",
                         self.install / ("onnxruntime.dll" if win else "libonnxruntime.so")):
                old = file.read_bytes()
                file.unlink()
                with self.assertRaises(OSError):
                    pro_ai.check(self.install, windows=win)
                file.write_bytes(b"x" * len(old))
                with self.assertRaises(ValueError):
                    pro_ai.check(self.install, windows=win)
                file.write_bytes(old)
            extra = models / "extra.onnx"
            extra.write_bytes(b"fixture")
            with self.assertRaisesRegex(ValueError, "unexpected"):
                pro_ai.check(self.install, windows=win)
            extra.unlink()
