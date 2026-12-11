#!/usr/bin/env bash
# Two isolated clients, one completed stock match. Never contact a public server.
set -euo pipefail
cd "$(dirname "$0")/.."
root="$PWD/.local/arena"
game="$root/MeleeUnlocked-1.0.70"
if [[ $# != 1 || ! -f $1 || ! -x $game/melee_source ]]; then
    echo "Usage: tools/arena-smoke.sh /absolute/path/to/disc.iso (see docs/arena-check.md)" >&2
    exit 2
fi
out=$(mktemp -d "$root/run.XXXXXX")
echo "Local logs: $out"
for i in 0 1; do
    d="$out/$i"
    mkdir -p "$d/user"
    printf 'startup 0\nvolume 0\nslippi_spectator 0\n' > "$d/settings.ini"
    # Walk off the stage at staggered intervals to force a quick, ordinary result.
    printf '@match\n@loop 240\n0\n%d sx=-127\n238\n' "$((20+50*i))" > "$d/input.txt"
done

# Shared loopback inside a new network namespace. No real home, sign-in, USB or display.
timeout -k 3 120 bwrap --die-with-parent --new-session --unshare-all --clearenv \
    --ro-bind /usr /usr --symlink usr/bin /bin --symlink usr/lib /lib --symlink usr/lib /lib64 \
    --ro-bind /etc/fonts /etc/fonts --ro-bind /etc/ld.so.cache /etc/ld.so.cache \
    --proc /proc --dev /dev --tmpfs /tmp --tmpfs /dev/shm \
    --ro-bind "$game" /game --ro-bind "$(realpath "$1")" /disc.iso \
    --bind "$out" /work --chdir /work --setenv PATH /usr/bin --setenv HOME /tmp \
    --setenv LANG C.UTF-8 --setenv MELEE_NO_GC_ADAPTER 1 --setenv MELEE_ARENA_NO_VIEWER 1 \
    --setenv SDL_AUDIODRIVER dummy --setenv LD_LIBRARY_PATH /game/lib \
    --setenv MELEE_ARENA_TEST_PLAN 'cpu:0:0-2-5,cpu:0:1-20-5,doubles:0,cpu:1:0-9-5,cpu:1:1-7-5' \
    -- /bin/bash -eu -c '
    for i in 0 1; do
        d=/work/$i
        (cd "$d"; exec /game/melee_source --iso /disc.iso --headless --hidden --volume 0 \
            --frames 8500 --fast --script "$d/input.txt" --replay-dir "$d" --log-file "$d/port.log" \
            --user-dir "$d/user" --settings-path "$d/settings.ini" --load-settings --time-base 1 \
            --online-test direct --local-peer "$i:$((47000+i)):127.0.0.1:$((47001-i))" \
            --arena-test "$i/2/44000") > "$d/output" 2>&1 &
        pids[$i]=$!
        sleep 0.5
    done
    wait "${pids[0]}"
    wait "${pids[1]}"'

python3 tools/check-arena.py "$out"
