"""Release fixtures are served only over loopback."""
import asyncio
import hashlib
import io
import json
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import tempfile
import threading
import unittest
from unittest.mock import patch
from zipfile import ZipFile, ZipInfo

from launcher import updater


def archive(entries):
    data = io.BytesIO()
    with ZipFile(data, 'w') as out:
        for name, content in entries:
            out.writestr(name, content)
    return data.getvalue()


class Updates(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.files = {}

        class Handler(BaseHTTPRequestHandler):
            def do_GET(self):
                if self.path not in cls.files:
                    return self.send_error(404)
                body = cls.files[self.path]
                self.send_response(200)
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                self.wfile.write(body)

            def log_message(self, *args):
                pass

        server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
        cls.addClassCleanup(server.server_close)
        threading.Thread(target=server.serve_forever, daemon=True).start()
        cls.addClassCleanup(server.shutdown)
        cls.url = f'http://127.0.0.1:{server.server_port}/latest'

    def setUp(self):
        self.root = Path(self.enterContext(tempfile.TemporaryDirectory()))
        self.files.clear()
        self.asset = dict(name='kit.zip', url='/kit.zip')
        self.release = dict(version='3.10.0', notes='A new route', assets=[self.asset])
        self.package([('launcher.py', 'new')])

    def package(self, entries):
        self.files['/kit.zip'] = archive(entries)
        self.asset['sha256'] = hashlib.sha256(self.files['/kit.zip']).hexdigest()

    def check(self):
        self.files['/latest'] = json.dumps(self.release).encode()
        return updater.check(self.url)

    def test_current_and_available(self):
        for version in ('v3.8.0', '3.7.99'):
            self.release['version'] = version
            self.assertIsNone(self.check())
        self.release['version'] = '3.10.0'
        release = self.check()
        self.assertEqual((release.version, release.notes), ('3.10.0', 'A new route'))

    def test_github(self):
        asset = dict(name='kit.zip', browser_download_url='/kit.zip', digest='sha256:'+self.asset['sha256'])
        self.release = dict(tag_name='v4.0.0', body='New fights', assets=[asset])
        self.assertEqual(self.check().notes, 'New fights')
        del asset['digest']
        with self.assertRaisesRegex(ValueError, 'SHA-256'):
            self.check()
        self.release['assets'].append(dict(name='SHA256SUMS', browser_download_url='/sums'))
        self.files['/sums'] = ('0'*64+'  other.zip\n'+self.asset['sha256']+' *kit.zip\n').encode()
        self.assertEqual(self.check().sha256, self.asset['sha256'])

    def test_corrupt(self):
        release = self.check()
        self.files['/kit.zip'] += b'oops'
        with self.assertRaisesRegex(ValueError, 'SHA-256'):
            updater.apply(release, self.root)
        self.assertFalse(list(self.root.iterdir()))

    def test_unsafe_paths(self):
        link = ZipInfo('link')
        link.external_attr = 0o120777 << 16
        for path in ('../bad', 'a/../../bad', '/bad', 'C:/bad', '..\\bad', 'a:bad', 'CON', link):
            with self.subTest(path=path):
                self.package([('launcher.py','new'), (path,'bad')])
                with self.assertRaises(ValueError):
                    updater.apply(self.check(), self.root)
                self.assertFalse(list(self.root.iterdir()))

    def test_symlink_and_rollback(self):
        (self.root/'launcher.py').write_text('old')
        (self.root/'link').symlink_to(self.root/'.local')
        self.package([('launcher.py','new'), ('link/file','bad')])
        with self.assertRaises(ValueError):
            updater.apply(self.check(), self.root)
        self.assertEqual((self.root/'launcher.py').read_text(), 'old')
        self.assertFalse((self.root/'.local').exists())

    def test_preserves_local(self):
        saved = ('.local/records/classic.sqlite', '.local/launcher-prefs.json', '.local/disc.iso', '.local/pro-ai/model')
        for name in saved:
            path = self.root/name
            path.parent.mkdir(exist_ok=True, parents=True)
            path.write_bytes(b'original')
        self.package([(name, 'overwrite') for name in saved]+[('launcher.py','new'), ('tools/file','ok')])
        updater.apply(self.check(), self.root)
        self.assertEqual((self.root/'launcher.py').read_text(), 'new')
        self.assertEqual((self.root/'tools/file').read_text(), 'ok')
        for name in saved:
            self.assertEqual((self.root/name).read_bytes(), b'original')

    def test_portable_windows_kit(self):
        from native import preflight
        app = self.root/'App'
        (app/'.local/host').mkdir(parents=True)
        (app/'host.exe').write_bytes(b'old')
        (app/'.local/host/native.version').write_text('old')
        (app/'.local/launcher-prefs.json').write_text('saved')
        self.package([('Last-Heart.cmd', 'launch'), ('App/host.exe', 'new'),
                      ('App/tools/launcher/__main__.py', 'launcher'),
                      ('App/.local/host/native.version', 'updated'),
                      ('App/.local/launcher-prefs.json', 'bad')])
        self.asset['name'] = 'Last-Heart-Windows.zip'
        self.release['assets'].append(dict(name='Last-Heart-Linux.zip', url='/other', sha256='0'*64))
        steps = []
        with patch('sys.platform', 'win32'):
            updater.apply(self.check(), app, lambda stage, percent: steps.append(percent))
            self.assertEqual(preflight.build_stamp(app).read_text(), 'updated')
        self.assertEqual(steps, [85, 90, 95])
        self.assertEqual((app/'host.exe').read_bytes(), b'new')
        self.assertEqual((self.root/'Last-Heart.cmd').read_text(), 'launch')
        self.assertEqual((app/'.local/host/native.version').read_text(), 'old')
        self.assertEqual((app/'.local/launcher-prefs.json').read_text(), 'saved')

    def test_url_default_and_saved_preference(self):
        from launcher.config import load_prefs, save_prefs
        path = self.root/'prefs.json'
        with patch.dict('os.environ', LAST_HEART_UPDATE_URL=self.url):
            prefs = load_prefs(path)
            self.assertEqual(prefs['update_url'], self.url)
            save_prefs(dict(prefs, update_url='  '), path)
            self.assertEqual(load_prefs(path)['update_url'], '')

    def test_invalid_release_source(self):
        with self.assertRaisesRegex(ValueError, 'HTTPS'):
            updater.check('file:///tmp/latest')
        self.asset['url'] = 'file:///tmp/kit.zip'
        with self.assertRaisesRegex(ValueError, 'HTTPS'):
            self.check()

    def test_locked_file_rolls_back_changes(self):
        (self.root/'first').write_text('original')
        (self.root/'last').write_text('locked')
        self.package([('first','changed'), ('folder/middle','added'), ('last','changed')])
        replace = Path.replace

        def locked(source, dest):
            if dest == self.root/'last':
                raise PermissionError()
            return replace(source, dest)

        with patch.object(Path, 'replace', locked), self.assertRaisesRegex(ValueError, 'locked'):
            updater.apply(self.check(), self.root)
        self.assertEqual((self.root/'first').read_text(), 'original')
        self.assertEqual((self.root/'last').read_text(), 'locked')
        self.assertFalse((self.root/'folder').exists())

    def test_controller_download_and_restart_gate(self):
        from launcher.session import LauncherController

        async def run():
            self.files['/latest'] = json.dumps(self.release).encode()
            prefs = self.root/'.local/launcher-prefs.json'
            with patch('launcher.session.check_environment', return_value={'models': 1}), \
                    patch('launcher.session.ROOT', self.root):
                ctrl = LauncherController(prefs_path=prefs)
                await ctrl.update_prefs({'update_url': self.url})
                original = prefs.read_bytes()
                ctrl.start_update()
                await asyncio.gather(*ctrl._bg_tasks)
                self.assertTrue(ctrl.snapshot()['update']['available'])
                ctrl.start_update(install=True)
                await asyncio.gather(*ctrl._bg_tasks)
                self.assertTrue(ctrl.snapshot()['update']['installed'])
                self.assertEqual((self.root/'launcher.py').read_text(), 'new')
                self.assertEqual(prefs.read_bytes(), original)
                with self.assertRaisesRegex(ValueError, 'restart'):
                    await ctrl._require_ready_disc()

        asyncio.run(run())

    def test_offline(self):
        with self.assertRaisesRegex(ValueError, 'release'):
            updater.check(self.url+'/missing')
