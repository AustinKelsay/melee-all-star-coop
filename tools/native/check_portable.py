"""Verify the exact Windows handoff archive without a Wine installation."""
from hashlib import sha256
from pathlib import PurePosixPath
from zipfile import ZipFile

from .invite import object_library, version
from .portable import DIST, LOCAL, ROOT, guest_files


def check_guest_files(archive):
    # Reporting can change independently of the network compatibility stamp.
    files = dict(guest_files())
    for script in ('diagnostics.py', 'report.py'):
        files['App/tools/native/'+script] = (ROOT/'tools/native'/script).read_bytes()
    for name, data in files.items():
        if not data or name not in archive.namelist() or archive.read(name) != data:
            raise ValueError(f"Missing or outdated guest file: {name}")


def check():
    stamp = 'App/.local/host/native.version'
    with ZipFile(DIST) as archive:
        names = archive.namelist()
        if archive.testzip() or len(names) != len(set(names)):
            raise ValueError('Corrupt or duplicate file in the Windows ZIP')
        for name in names:
            path = PurePosixPath(name.lower())
            if (name != stamp and {'.local', 'user', '..'}.intersection(path.parts)
                    or path.is_absolute() or path.suffix in {'.iso', '.gcm', '.rvz', '.slp', '.raw', '.onnx'}):
                raise ValueError(f'Unexpected file in the Windows ZIP: {name}')
        check_guest_files(archive)
        if object_library(ROOT, "linux"):
            for name in ("melee_game.dll", "melee_game.snapexcl"):
                if archive.read("App/engine/"+name) != (LOCAL/"entities/windows"/name).read_bytes():
                    raise ValueError("Stale Sanctuary engine in Windows ZIP")
        for name in ('App/python/python.exe', 'App/python/pythonw.exe',
                     'App/tools/native/pro_ai.py', 'App/tools/native/guest.py', 'App/tools/native/preflight.py',
                     'App/tools/launcher/__main__.py', 'App/tools/launcher/ui/index.html',
                     'App/runtime/aiortc/__init__.py'):
            if not archive.getinfo(name).file_size:
                raise ValueError(f'Empty guest component: {name}')
        if archive.read(stamp).decode().strip() != version():
            raise ValueError('Windows ZIP is stale')
        if archive.read('App/host.exe') != (LOCAL/'win-build/port/melee_source.exe').read_bytes():
            raise ValueError('Windows ZIP contains a different host executable')
    print('Verified Windows ZIP', version(), 'SHA-256', sha256(DIST.read_bytes()).hexdigest())


if __name__ == '__main__':
    check()
