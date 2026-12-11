"""Build just the Windows source host with clang-cl, xwin and the verified release shaders."""
import os
from pathlib import Path
import shutil
import subprocess
import sys

from arena_friend import verify, WINDOWS
from . import build_windows as win
from .invite import version

PORTABLE = win.LOCAL/'portable'


def main():
    sdk = Path(os.getenv('XWIN_SDK', PORTABLE/'sdk')).resolve()
    include = [sdk/'crt/include', *(sdk/'sdk/include'/part for part in ('ucrt','shared','um','winrt'))]
    libraries = [sdk/f'{part}/x86_64' for part in ('crt/lib','sdk/lib/ucrt','sdk/lib/um')]
    if not all(p.is_dir() for p in include + libraries):
        sys.exit('Prepare the x64 xwin SDK first. See docs/native.md.')
    linker = shutil.which('lld-link') or next((Path.home()/'.rustup/toolchains').glob('stable-*/lib/rustlib/x86_64-unknown-linux-gnu/bin/gcc-ld/lld-link'), None)
    if not linker:
        # Rust also ships the LLVM COFF linker.
        root = Path(subprocess.check_output(['rustc','--print','sysroot'], text=True).strip())
        linker = root/'lib/rustlib/x86_64-unknown-linux-gnu/bin/gcc-ld/lld-link'
    if not Path(linker).is_file():
        sys.exit('Missing lld-link')
    verify(win.LOCAL/'arena/windows.zip', WINDOWS, 'Windows archive')
    # Keep the Linux host checkout and its build cache untouched.
    win.SOURCE = win.LOCAL/'win-src'
    win.BUILD = win.LOCAL/'win-build'
    if not win.SOURCE.exists() and (win.LOCAL/'upstream').is_dir():
        subprocess.run(['git','clone','-q',win.LOCAL/'upstream',win.SOURCE],check=True)
    args = win.prepare()
    # Only the static guest uses MSVC-specific interpreter stencils. The source
    # executable supplies its own dispatch boundary and loads melee_game.dll.
    p = win.SOURCE/'port/CMakeLists.txt'
    original = p.read_bytes()
    updated = original.replace(b'include(runtime/ppc/ram_translator.cmake)', b'# No static guest in this build')
    if original != updated:
        p.write_bytes(updated)
    p = win.SOURCE/'CMakeLists.txt'
    option = 'target_compile_options(native_animation PRIVATE /EHsc)'
    if option not in p.read_text():
        with p.open('a') as out:
            out.write('\n'+option+'\n')
    tools = PORTABLE/'bin'
    tools.mkdir(parents=True, exist_ok=True)
    if not (tools/'mt.exe').exists():
        (tools/'mt.exe').symlink_to(shutil.which('llvm-mt'))
    os.environ['PATH'] = str(tools)+os.pathsep+os.environ['PATH']
    os.environ['INCLUDE'] = ';'.join(map(str, include))
    os.environ['LIB'] = ';'.join(map(str, libraries))
    flags = ' '.join('-imsvc'+str(p) for p in include)
    link = ' '.join('-libpath:'+str(p) for p in libraries) + ' /STACK:8388608'
    subprocess.run(['cmake','-G','Ninja','-S',win.SOURCE,'-B',win.BUILD,*args,
        '-DCMAKE_SYSTEM_NAME=Windows','-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY',
        '-DCMAKE_C_COMPILER=clang-cl','-DCMAKE_CXX_COMPILER=clang-cl',
        '-DCMAKE_AR='+shutil.which('llvm-lib'), '-DCMAKE_RC_COMPILER='+shutil.which('llvm-rc'),
        '-DCMAKE_LINKER='+str(linker), '-DCMAKE_C_FLAGS='+flags,'-DCMAKE_CXX_FLAGS='+flags,
        '-DCMAKE_EXE_LINKER_FLAGS='+link,'-DCMAKE_BUILD_TYPE=Release',
        '-DMELEE_DXC_EXECUTABLE='+str(win.ROOT/'tools/native/shaders.py')], check=True)
    subprocess.run(['ninja','-C',win.BUILD,'-j',os.getenv('JOBS','5'),'melee_source'],check=True)
    (win.BUILD/'native.version').write_text(version()+'\n')


if __name__ == '__main__':
    main()
