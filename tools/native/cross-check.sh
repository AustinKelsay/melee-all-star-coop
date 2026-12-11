#!/usr/bin/env bash
# Check our four translation units against x64 Windows headers. No MSVC link.
set -euo pipefail
cd "$(dirname "$0")/../.."
[[ -x .local/cross/bin/python ]] || uv venv --python 3.11 .local/cross
uv pip install --python .local/cross/bin/python ziglang==0.13.0
port=.local/upstream/port
for file in tools/arena/{play,probe,draw}.cpp src/run.cpp; do
    .local/cross/bin/python -m ziglang c++ -target x86_64-windows-gnu -std=c++17 \
        -mavx2 -DNOMINMAX -DMU_BYTESWAP_DEFINED -Itools/arena -Isrc \
        -I"$port/runtime/ppc" -I"$port/runtime/host" -I"$port/third_party/imgui" \
        -c "$file" -o ".local/cross/$(basename "$file" .cpp).obj"
done
file .local/cross/*.obj
