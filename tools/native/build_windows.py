"""Build the Windows campaign executable in a fresh kit with MSVC x64."""
from pathlib import Path
import shutil
import subprocess
import sys
import urllib.request
import zipfile

from arena_friend import WINDOWS, verify
from .invite import version
from .windows import GAME, ROOT

LOCAL = ROOT/'.local'
SOURCE = LOCAL/'upstream'
BUILD = LOCAL/'host'
TAG = "v1.0.70"
COMMIT = "c2c3ab14bff5b0c114bfc470fa34e66441959b5b"
REPO = "https://github.com/Hero88go/melee-unlocked"
FLAGS = ['-DMELEE_BUILD_EXPERIMENTAL_PORT=ON', '-DMELEE_CPU_BASELINE=AVX2',
         '-DYOUGAME_RANKED_BRANCH=ON', '-DMELEE_DOUBLES=ON', '-DMELEE_SQUAD_STRIKE=ON',
         '-DYOUGAME_AGENT_TEST_HOOK=OFF', '-DCMAKE_CXX_STANDARD=17']


def prepare():
    if not SOURCE.exists():
        subprocess.run(['git', 'clone', '-c', 'core.autocrlf=false', '--branch', TAG, '--depth', '1',
                        '--single-branch', REPO+'.git', SOURCE], check=True)
    if subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=SOURCE, text=True).strip() != COMMIT:
        sys.exit('Unexpected upstream revision')
    subprocess.run([sys.executable, ROOT/"tools/arena/upgrade.py"], cwd=SOURCE, check=True)
    for file in ('host.patch', 'game-select.patch', 'team-select.patch', 'rules-hand.patch', 'scene.patch', 'music.patch', 'pro-ai.patch', 'objects.patch'):
        patch = ROOT/'tools/arena'/file
        if subprocess.run(['git', 'apply', '--reverse', '--check', patch], cwd=SOURCE,
                          stderr=subprocess.DEVNULL).returncode:
            subprocess.run(['git', 'apply', patch], cwd=SOURCE, check=True)
    subprocess.run([sys.executable, ROOT/'tools/arena/headers.py'], cwd=SOURCE, check=True)
    # The source host loads the release DLL. Configure the unused static
    # guest target with the same empty name table as source_guest_boundary.
    gen = BUILD/'decls'
    gen.mkdir(parents=True, exist_ok=True)
    for header in ('hle_decls.h', 'guest_symbols.h'):
        shutil.copyfile(SOURCE/'port/generated'/header, gen/header)
    (gen/'guest_sources.cmake').write_text('set(GUEST_SOURCES "")\n')
    shutil.copyfile(SOURCE/'port/app/source_guest_boundary.cpp', gen/'function_names.cpp')
    (gen/'gecko_data.cpp').write_text('// Source-only build\n')
    return [*FLAGS, f'-DPORT_GEN={gen.as_posix()}', f'-DPython3_EXECUTABLE={Path(sys.executable).as_posix()}']


def release(progress=None):
    archive = GAME.parent/'windows.zip'

    def report(stage, percent, received, size):
        if progress is not None:
            progress(dict(stage=stage, percent=percent, bytes=received, totalBytes=size))

    if not archive.exists():
        temporary = archive.with_suffix('.part')
        url = f'{REPO}/releases/download/{TAG}/{GAME.name}-win64.zip'
        try:
            received = 0
            with urllib.request.urlopen(url, timeout=90) as response, temporary.open('wb') as out:
                size = int(response.headers.get('Content-Length') or 0)
                report('downloading', 0, 0, size)
                while chunk := response.read(65536):
                    out.write(chunk)
                    received += len(chunk)
                    percent = min(94, received * 94 // size) if size else 0
                    report('downloading', percent, received, size)
            report('verifying', 95, received, size)
            verify(temporary, WINDOWS, 'Windows archive')
            temporary.replace(archive)
        finally:
            temporary.unlink(missing_ok=True)
    else:
        size = archive.stat().st_size
        report('verifying', 95, size, size)
        verify(archive, WINDOWS, 'Windows archive')
    size = archive.stat().st_size
    report('extracting', 98, size, size)
    with zipfile.ZipFile(archive) as z:
        z.extractall(GAME.parent)
    report('ready', 100, size, size)


def main():
    if sys.platform != 'win32':
        sys.exit('Run the full build with Windows x64 and Visual Studio 2022.')
    GAME.parent.mkdir(parents=True, exist_ok=True)
    stamp = BUILD/'native.version'
    stamp.unlink(missing_ok=True)
    flags = prepare()
    subprocess.run(['cmake', '-S', SOURCE, '-B', BUILD, '-G', 'Visual Studio 17 2022',
                    '-A', 'x64', *flags], check=True)
    subprocess.run(['cmake', '--build', BUILD, '--config', 'Release', '--target',
                    'melee_source', '--parallel', '4'], check=True)
    release()
    out = BUILD/'port/Release'
    shutil.copy2(out/'melee_source.exe', GAME)
    for shader in out.glob('*.dxil'):
        shutil.copy2(shader, GAME)
    stamp.write_text(version()+'\n')
    print('Native build ready', version())


if __name__ == '__main__':
    main()
