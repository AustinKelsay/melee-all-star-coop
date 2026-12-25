"""Assemble the Windows guest with embedded Python, binary wheels and the compiled host."""
from pathlib import Path
import subprocess
import tempfile
import urllib.request
from zipfile import ZIP_DEFLATED, ZipFile

from arena_friend import verify
from .build_windows import LOCAL, ROOT, COMMIT, REPO
from .invite import object_library, version
from .kit import pack

PYTHON = 'https://www.python.org/ftp/python/3.11.9/python-3.11.9-embed-amd64.zip'
DIGEST = '009d6bf7e3b2ddca3d784fa09f90fe54336d5b60f0e0f305c37f400bf83cfd3b'
WINDOWS = ROOT/'tools/native/windows'
DIST = ROOT/'dist/Last-Heart-Windows.zip'


def guest_files():
    guide = ROOT/'dist/The_Last_Heart_Player_Guide.pdf'
    if guide.is_file():
        yield guide.name, guide.read_bytes()
    for source, name in (("Play.cmd", "Last-Heart.cmd"), ("Portable.cmd", "Join.cmd"), ("Check.cmd", "Check.cmd"),
                         ("Models.cmd", "Models.cmd"), ("Report.cmd", "Report.cmd"), ("PLAY.txt", "START-HERE.txt")):
        text = (WINDOWS/source).read_text(encoding="utf-8")
        yield name, text.replace("\n", "\r\n").encode("utf-8")


def build():
    compiled = LOCAL/'win-build'
    if (compiled/'native.version').read_text().strip() != version():
        raise ValueError('Rebuild the Windows host first')
    work = LOCAL/'portable'
    python = work/'python.zip'
    if not python.exists():
        urllib.request.urlretrieve(PYTHON, python.with_suffix('.part'))
        verify(python.with_suffix('.part'), DIGEST, 'Embedded Python')
        python.with_suffix('.part').replace(python)
    verify(python, DIGEST, 'Embedded Python')
    DIST.parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=work) as temp:
        tmp = Path(temp)
        subprocess.run(['uv','pip','install','--python-platform','windows','--python-version','3.11',
                        '--target',tmp/'runtime','--only-binary',':all:',
                        '-r',WINDOWS/'requirements.txt'], check=True)
        pack(tmp/'source.zip')
        with ZipFile(tmp/'source.zip') as source, ZipFile(python) as embed, \
                ZipFile(DIST.with_suffix('.part'),'w',ZIP_DEFLATED) as out:
            for name, data in guest_files():
                out.writestr(name, data)
            for name in source.namelist():
                if name.startswith(('src/', 'tools/')):
                    out.writestr('App/'+name, source.read(name))
            for name in ('guest.py','cross_build.py','shaders.py','portable.py','kit.py'):
                out.write(ROOT/'tools/native'/name,'App/tools/native/'+name)
            for path in sorted((ROOT/'tools/launcher').rglob('*')):
                if path.is_file() and '__pycache__' not in path.parts:
                    out.write(path, Path('App')/path.relative_to(ROOT))
            out.write(WINDOWS/'requirements.txt','App/tools/native/windows/requirements.txt')
            out.write(LOCAL/'win-src/LICENSE','App/LICENSE-Melee-Unlocked.txt')
            out.writestr('App/SOURCE.txt', f'Melee Unlocked 1.0.70\n{REPO}/tree/{COMMIT}\n'
                         'Changes in tools/arena/host.patch, tools/arena and src. Build with tools/native/cross_build.py.\n')
            if object_library(ROOT, "linux"):
                for name in ("melee_game.dll", "melee_game.snapexcl"):
                    out.write(LOCAL/"entities/windows"/name, "App/engine/"+name)
            out.write(compiled/'port/melee_source.exe','App/host.exe')
            out.write(compiled/'native.version','App/.local/host/native.version')
            for name in embed.namelist():
                if name != 'python311._pth':
                    out.writestr('App/python/'+name, embed.read(name))
            out.writestr('App/python/python311._pth', 'python311.zip\r\n.\r\n..\\runtime\r\n..\\tools\r\n')
            # The embeddable interpreter does not run the wheel's site setup.
            # Place the checksum DLL next to its extension for Windows loading.
            out.write(tmp/'runtime/google_crc32c/extra-dll/crc32c.dll', 'App/runtime/google_crc32c/crc32c.dll')
            for path in sorted((tmp/'runtime').rglob('*')):
                relative = path.relative_to(tmp)
                if path.is_file() and relative.parts[1] != 'bin' and '__pycache__' not in relative.parts:
                    out.write(path, Path('App')/relative)
        DIST.with_suffix('.part').replace(DIST)
    print(DIST)


if __name__ == '__main__':
    build()
