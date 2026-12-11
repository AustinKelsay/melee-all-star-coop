#!/usr/bin/env bash
# Offline fixture for the extracted Windows kit on a prepared Linux dev checkout.
set -euo pipefail
cd "$(dirname "$0")/../.."
export PATH="$PWD/.local/env/bin:$PWD/.local/deps/usr/bin:$PATH"
base=$PWD
kit=$(mktemp -d "$base/.local/Windows kit.XXXXXX")
trap 'rm -rf -- "$kit"' EXIT
python3 -m zipfile -e dist/last-heart-native-windows.zip "$kit"
cd "$kit"
export PYTHONPATH="$kit/tools"
mkdir -p .local/arena
cp --reflink=auto "$base/.local/arena/windows.zip" .local/arena/
git clone --quiet -c core.autocrlf=false "$base/.local/upstream" .local/upstream
"$base/.local/remote-env/bin/python" -m native.play --help >/dev/null
python3 - <<'PY'
import subprocess
from native.build_windows import prepare, release, BUILD, SOURCE, GAME
release()
assert (GAME/'melee_game.dll').is_file()
flags = prepare()
# Validate the source graph only. dxc.exe will only exist on a Windows builder.
subprocess.run(['cmake', '-G', 'Ninja', '-S', SOURCE, '-B', BUILD, *flags,
                '-DCMAKE_SYSTEM_NAME=Windows', '-DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY',
                '-DCMAKE_C_COMPILER=clang-cl', '-DCMAKE_CXX_COMPILER=clang-cl',
                '-DCMAKE_AR=/usr/bin/llvm-lib', '-DCMAKE_RC_COMPILER=/usr/bin/llvm-rc',
                '-DCMAKE_SUPPRESS_REGENERATION=ON', '-DMELEE_DXC_EXECUTABLE=dxc.exe',
                '-DCMAKE_BUILD_TYPE=Release'], check=True)
subprocess.run(['ninja', '-C', BUILD, '-n', 'melee_source'], check=True, stdout=subprocess.DEVNULL)
commands = subprocess.check_output(['ninja', '-C', BUILD, '-t', 'commands', 'melee_source'], text=True)
for source in ('tools/arena/play.cpp', 'tools/arena/probe.cpp', 'tools/arena/draw.cpp', 'src/run.cpp'):
    assert source in commands, source
print('PASS clean Windows kit, release verification, patch and CMake generation. No MSVC build or game launch.')
PY
