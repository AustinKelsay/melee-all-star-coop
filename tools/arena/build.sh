#!/usr/bin/env bash
# Build only the private test host. Keep the stock game library and disc unchanged.
set -euo pipefail
cd "$(dirname "$0")/../../.local"
export PATH="$PWD/env/bin:$PWD/deps/usr/bin:$PATH"
export CMAKE_PREFIX_PATH="$PWD/deps/usr${CMAKE_PREFIX_PATH:+:$CMAKE_PREFIX_PATH}"
release="$PWD/arena/MeleeUnlocked-1.0.70"
[[ -f "$release/melee_game.so" ]] || { echo "Missing Linux release. See docs/arena-check.md." >&2; exit 2; }
if [[ ! -d upstream ]]; then
    git clone --branch v1.0.70 --depth 1 --single-branch https://github.com/Hero88go/melee-unlocked.git upstream
fi
cd upstream
[[ $(git rev-parse HEAD) == c2c3ab14bff5b0c114bfc470fa34e66441959b5b ]] || {
    echo "Expected the pinned v1.0.70 commit" >&2; exit 2;
}
python3 ../../tools/arena/upgrade.py
for patch in ../../tools/arena/{host,linux-scan,game-select,team-select,rules-hand,scene,music,pro-ai,objects}.patch ../../tools/desktop/{embed,front}.patch ../../tools/arena/{continuous,seat,entry,session}.patch; do
    if ! git apply --check --reverse "$patch" 2>/dev/null; then
        git apply --check "$patch"
        git apply "$patch"
    fi
done
# Refresh an opted-in engine before stamping a compatible host. Stock-only
# installations can continue building without the game source toolchain.
if [[ ${COOP_BUILD_OBJECTS:-0} == 1 || -f ../entities/game/melee_game.so ]]; then
    python3 ../../tools/arena/engine.py
    python3 ../../tools/arena/seat_engine.py
fi
python3 ../../tools/arena/headers.py
cmake -S . -B ../host -G Ninja -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DCMAKE_CXX_STANDARD=17 -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_CXX_FLAGS_RELEASE="-O1 -DNDEBUG" -DMELEE_BUILD_NATIVE_LINUX=ON \
    -DMELEE_CPU_BASELINE=AVX2 -DMELEE_LINUX_GAME_LIBRARY="$release/melee_game.so" \
    -DMELEE_LINUX_GRAPHICS=ON -DYOUGAME_AGENT_TEST_HOOK=OFF -DYOUGAME_RANKED_BRANCH=ON \
    -DMELEE_DOUBLES=ON -DMELEE_PORT_GEN="$PWD/port/generated" -DMELEE_SQUAD_STRIKE=ON
cmake --build ../host --target melee_source -j "${JOBS:-4}"
python3 ../../tools/native/invite.py > ../host/native.version
cp ../host/native.version ../host/home.version
