#!/usr/bin/env bash
# Private two-client rehearsal, no Slippi account, sockets confined to loopback.
set -euo pipefail
cd "$(dirname "$0")/../.."
root="$PWD/.local/arena"
game="$root/MeleeUnlocked-1.0.70"
host="$PWD/.local/host/port/linux/full/melee_source"
scenario=${2:-save}
profile=${3:-local}
if [[ $# -lt 1 || $# -gt 3 || ! -f $1 || ! -x $host ]]; then
    echo "Usage: tools/arena/test.sh /absolute/path/to/disc.iso [fixture|reverse|mismatch|save|heal-a|heal-b|victory|duo|swap|silent|drop|classic|themed] [local|regional|rough]" >&2
    exit 2
fi
extra=()
plan='cpu:0:0-2-5,cpu:0:1-20-5,doubles:0'
case "$scenario" in
    fixture|reverse|mismatch)
        mode=fixture
        if [[ "$scenario" = reverse ]]; then extra+=(--setenv COOP_REVERSE 1); fi
        ;;
    save|heal-a|heal-b|victory) mode="$scenario" ;;
    classic|themed)
        mode=duo
        if [[ $scenario == themed ]]; then COOP_CLASSIC=7-easy-33811-curated-progressive-off-themed; fi
        spec=$(python3 tools/native/invite.py "${COOP_CLASSIC:?Set the Classic opener settings}")
        extra+=(--setenv COOP_CLASSIC "$spec")
        ;;
    duo|swap|silent|drop)
        mode=duo
        if [[ $scenario == swap ]]; then extra+=(--setenv COOP_REVERSE 1); fi
        ;;
    *) echo "Unknown scenario: $scenario" >&2; exit 2 ;;
esac
if [[ $mode != duo ]]; then plan+=',cpu:1:0-9-5,cpu:1:1-7-5'; fi
network=()
deadline=120
if [[ $profile != local ]]; then
    case "$scenario" in duo|swap) ;; *) echo "Choose duo or swap for network tests" >&2; exit 2 ;; esac
    # Capabilities apply only in the new user/network namespaces. Drop all of
    # them before launching either game. No system network settings change.
    deadline=210
    network=(--uid 0 --gid 0 --cap-add CAP_NET_ADMIN --cap-add CAP_SETPCAP
             --ro-bind "$PWD/tools/arena_network.py" /network.py
             --setenv COOP_NETNS isolated -- /usr/bin/python3 -I /network.py "$profile")
else
    network=(--)
fi
out=$(mktemp -d "$root/run.XXXXXX")
echo "Local $scenario logs: $out"
for i in 0 1; do
    d="$out/$i"
    mkdir -p "$d/user"
    printf 'startup 0\nvolume 0\nslippi_spectator 0\n' > "$d/settings.ini"
    printf '[{"connectCode":"PEER#001","lastPlayed":""}]' > "$d/user/direct-codes.json"
    cp "$d/user/"{direct,teams}-codes.json
    # Navigate Direct, choose a fighter and let Arena lock in both matches.
    printf '400 sy=80\n408\n480 A\n490\n@scene 8\n60 sx=61 sy=127\n77\n100 A\n110\n@match\n' > "$d/input.txt"
    if [[ $mode == fixture ]]; then
        printf '@loop 240\n0\n%d sx=-127\n238\n' "$((20 + 50*i))" >> "$d/input.txt"
    elif [[ $mode == duo && $i == 1 ]]; then
        printf '@loop 24\n0 cy=-127\n8\n12 cy=127\n20\n' >> "$d/input.txt"
    else
        printf '@loop 24\n0 cy=-127\n5\n12 cy=127\n17\n' >> "$d/input.txt"
    fi
done
mkdir -p .local/deps/usr/lib
timeout -k 3 "$deadline" bwrap --die-with-parent --new-session --unshare-all --clearenv \
    --ro-bind /usr /usr --symlink usr/bin /bin --symlink usr/lib /lib --symlink usr/lib /lib64 \
    --ro-bind /etc/fonts /etc/fonts --ro-bind /etc/ld.so.cache /etc/ld.so.cache \
    --proc /proc --dev /dev --tmpfs /tmp --tmpfs /dev/shm \
    --ro-bind "$game" /game --ro-bind "$(realpath "$1")" /disc.iso \
    --bind "$out" /work --chdir /work --setenv PATH /usr/bin --setenv HOME /tmp \
    --setenv LANG C.UTF-8 --setenv MELEE_NO_GC_ADAPTER 1 --setenv MELEE_ARENA_NO_VIEWER 1 \
    --setenv SDL_AUDIODRIVER dummy --ro-bind "$host" /game/melee_source \
    --ro-bind "$PWD/.local/deps/usr/lib" /deps --tmpfs /game/lib --setenv LD_LIBRARY_PATH /deps \
    --setenv MELEE_ARENA_TEST_PLAN "$plan" \
    --setenv COOP_PROBE "$mode" "${extra[@]}" "${network[@]}" /bin/bash -eu -c '
    speed=(--fast)
    if [[ $2 != local ]]; then
        speed=()
        grep ^Cap /proc/self/status > /work/caps
        tc -j -s qdisc show dev lo > /work/before.json
        trap "tc -j -s qdisc show dev lo > /work/after.json" EXIT
    fi
    for i in 0 1; do
        d=/work/$i
        (
            cd "$d"
            if [[ $1 == mismatch && $i == 1 ]]; then export COOP_MISMATCH=1; fi
            index=$i
            frames=4600
            if [[ $1 == swap ]]; then frames=8500; fi
            character=2
            if [[ $COOP_PROBE == duo ]]; then
                if [[ $1 == swap ]]; then index=$((1-i)); fi
                if [[ $i == 0 ]]; then
                    export COOP_VOTES=01
                else
                    character=20
                    export COOP_VOTES=11
                    if [[ $1 == silent || $1 == drop ]]; then export COOP_VOTES=; fi
                    if [[ $1 == drop ]]; then frames=3000; fi
                fi
            fi
            # Stop after a single opening fight, regardless of its outcome.
            if [[ $1 == classic ]]; then
                export COOP_VOTES=
                frames=12000
            elif [[ $1 == themed ]]; then
                export COOP_VOTES=01
                frames=19500
            fi
            exec /game/melee_source --iso /disc.iso --headless --hidden --volume 0 \
                --frames "$frames" "${speed[@]}" --script "$d/input.txt" --replay-dir "$d" --log-file "$d/port.log" \
                --user-dir "$d/user" --settings-path "$d/settings.ini" --load-settings --time-base 1 \
                --arena-test "$index/2/44000/$character"
        ) > "$d/output" 2>&1 &
        pids[$i]=$!
        sleep 0.12
    done
    wait "${pids[0]}"
    wait "${pids[1]}"' bash "$scenario" "$profile"
if [[ $scenario == classic || $scenario == themed ]]; then
    python3 tools/classic_opener.py "$out" "$spec" "$scenario"
else
    python3 tools/arena_replay.py "$out" "$scenario" "$profile"
fi
