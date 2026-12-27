#!/usr/bin/env bash
# Two local seats, one visible game. No external network or account profile.
set -euo pipefail
disc=${1:-${MELEE_DISC:-}}
if [[ ! -f $disc ]]; then
    echo "Usage: tools/arena/play.sh /path/to/NTSC-1.02.iso [--solo|--practice|--pair|--pair-practice]" >&2
    exit 2
fi
disc=$(realpath "$disc")
cd "$(dirname "$0")/../.."
game="$PWD/.local/arena/MeleeUnlocked-1.0.70"
host="$PWD/.local/host/port/linux/full/melee_source"
[[ -x $host && -f $game/melee_game.so ]] || { echo "Build the private host first. See docs/play.md." >&2; exit 2; }
[[ ${DISPLAY:-} =~ ^:([0-9]+)(\.[0-9]+)?$ ]] || { echo "A local X11 or XWayland display is required." >&2; exit 2; }
socket=/tmp/.X11-unix/X${BASH_REMATCH[1]}
pair=0
practice=0
case ${2:-} in
    --solo)
        [[ -z ${COOP_STREAM_FILE:-} ]] || exit 2
        if [[ -z ${3:-} ]]; then set -- "$disc" --solo 13-normal-random; fi
        ;;
    --practice) practice=1 ;;
    --pair) pair=1 ;;
    --pair-practice) pair=1; practice=1 ;;
    "") ;;
    *) echo "Unknown option $2" >&2; exit 2 ;;
esac
extra=(--ro-bind "$socket" "$socket" --setenv DISPLAY "$DISPLAY" --setenv SDL_VIDEODRIVER x11)
# OpenGL picks its render scale before the desktop tiles the child window.
# 3x covers a 1440p display. Virtual seats use the software rasterizer.
scale=3
if [[ ${COOP_VIRTUAL:-} == 1 ]]; then scale=1; fi
scale=${COOP_RENDER_SCALE:-$scale}
[[ $scale =~ ^[1-6]$ ]] || { echo "COOP_RENDER_SCALE must be 1 to 6" >&2; exit 2; }
extra+=(--setenv COOP_RENDER_SCALE "$scale")
extra+=(--setenv COOP_VOLUME "${COOP_VOLUME:-35}")
if [[ -f ${XAUTHORITY:-$HOME/.Xauthority} ]]; then
    extra+=(--ro-bind "${XAUTHORITY:-$HOME/.Xauthority}" /tmp/auth --setenv XAUTHORITY /tmp/auth)
fi
if [[ ${COOP_VIRTUAL:-} == 1 ]]; then
    # Exercise the real record emitter without registering virtual sessions.
    if [[ ${2:-} == --solo ]]; then extra+=(--setenv COOP_TROPHIES 0); fi
    if [[ ${COOP_TEST_AUDIO:-} == 1 ]]; then extra+=(--setenv COOP_TEST_AUDIO 1); fi
    extra+=(--setenv MELEE_NO_GC_ADAPTER 1 --setenv LIBGL_ALWAYS_SOFTWARE 1 --setenv LP_NUM_THREADS 4 --setenv SDL_AUDIODRIVER dummy)
else
    for dev in /dev/dri /dev/nvidia{ctl,0,-modeset,-uvm} /dev/input/by-id/*-event-joystick; do
        if [[ -e $dev ]]; then dev=$(realpath "$dev"); extra+=(--dev-bind "$dev" "$dev"); fi
    done
    extra+=(--ro-bind /sys /sys --ro-bind-try /run/udev /run/udev --ro-bind-try /usr/share/glvnd /etc/glvnd)
    if [[ -S ${XDG_RUNTIME_DIR:-}/pulse/native ]]; then
        extra+=(--ro-bind "$XDG_RUNTIME_DIR/pulse/native" /tmp/pulse --setenv PULSE_SERVER unix:/tmp/pulse)
    fi
    for device in /sys/bus/usb/devices/*; do
        [[ -f "$device/idVendor" && -f "$device/idProduct" ]] || continue
        if [[ $(<"$device/idVendor") == 057e && $(<"$device/idProduct") == 0337 ]]; then
            printf -v dev '/dev/bus/usb/%03d/%03d' "$(<"$device/busnum")" "$(<"$device/devnum")"
            if [[ -w $dev ]]; then extra+=(--dev-bind "$dev" "$dev"); fi
        fi
    done
fi
if [[ ${COOP_HOME_PARENT:-} =~ ^[1-9][0-9]{0,9}$ && ( $pair == 0 || -n ${COOP_NATIVE_SEAT:-} ) && $practice == 0 && -z ${COOP_STREAM_FILE:-} ]]; then
    extra+=(--setenv COOP_HOME_PARENT "$COOP_HOME_PARENT")
elif [[ ${COOP_FULLSCREEN:-} == 1 && $pair == 0 && -z ${COOP_STREAM_FILE:-} ]]; then
    extra+=(--setenv COOP_FULLSCREEN 1)
fi
if [[ ${COOP_FROM_LAUNCHER:-} == 1 ]]; then
    extra+=(--setenv COOP_FROM_LAUNCHER 1)
fi
if [[ -n ${COOP_STREAM_FILE:-} ]]; then
    [[ $pair == 0 && -f $COOP_STREAM_FILE ]] || exit 2
    extra+=(--bind "$COOP_STREAM_FILE" /stream --setenv COOP_STREAM 1)
    if [[ ${COOP_VIRTUAL:-} == 1 ]]; then extra+=(--setenv MELEE_NO_GC_ADAPTER 1); fi
fi
pilot_mounts=()
campaign_mode=classic
if [[ -n ${3:-} ]]; then
    if [[ ${2:-} == --solo ]]; then
        classic=$(python3 tools/native/invite.py "$3" "${PARTNER:-none}" "${SOLO_SCALING:-1v1}")
    else
        classic=$(python3 tools/native/invite.py "$3" cpu 1v1)
    fi
    case $classic in
        *-adventure|*-adventure-*) campaign_mode=adventure ;;
        *-bossrush|*-bossrush-*) campaign_mode=bossrush ;;
        *-roguelike|*-roguelike-*) campaign_mode=roguelike ;;
    esac
    extra+=(--setenv COOP_CLASSIC "$classic")
    optional=()
    if (( !pair && !practice )) && [[ -z ${COOP_STREAM_FILE:-} ]]; then optional=(--optional); fi
    if [[ ${PARTNER:-cpu} == pro ]]; then
        [[ $2 == --solo ]] || { echo "PARTNER=pro is for make solo." >&2; exit 2; }
        optional+=(--partner)
        extra+=(--setenv COOP_PRO_PARTNER 1)
    fi
    trained=$(PYTHONPATH=tools python3 -m native.pro_ai --rules "$classic" "${optional[@]}" --cached)
    if [[ $trained == 1 || $trained == 2 ]]; then
        policies="$PWD/.local/pro-ai/ProAI"
        if [[ $trained == 2 ]]; then policies="$PWD/.local/pro-ai-plus/ProAI"; fi
        pilot_mounts=(--ro-bind "$PWD/.local/pro-ai/libonnxruntime.so" /game/lib/libonnxruntime.so
                      --ro-bind "$policies" /policies
                      --setenv MELEE_PRO_AI_DIR /policies --setenv COOP_PRO_AI "$trained")
        # Legacy paired invitations have no capability negotiation.
        if [[ ${MELEE_PRO_AI_BOSS:-0} == 1 && ($pair == 0 || ${COOP_FROM_LAUNCHER:-0} == 1) ]]; then
            if PYTHONPATH=tools python3 -m native.pro_ai --check-bosses --cached; then
                pilot_mounts+=(--ro-bind "$PWD/.local/pro-ai-bosses/ProAI" /bosses
                               --setenv MELEE_PRO_AI_BOSS 1 --setenv MELEE_PRO_AI_BOSS_DIR /bosses
                               --setenv MELEE_PRO_AI_HEAVY "${MELEE_PRO_AI_HEAVY:-1}")
                if [[ ${MELEE_PRO_AI_BOSS_TIER:-1} == 2 ]]; then
                    PYTHONPATH=tools python3 -m native.pro_ai --check-bosses-plus --cached
                    pilot_mounts+=(--ro-bind "$PWD/.local/pro-ai-bosses-plus/ProAI" /bosses-plus
                                   --setenv MELEE_PRO_AI_BOSS_PLUS_DIR /bosses-plus)
                fi
            elif (( pair )); then
                exit 2 # Never silently change a negotiated online session.
            fi
        fi
    fi
    if [[ ${SANCTUARY:-} == walk ]]; then extra+=(--setenv COOP_WALK 1); fi
fi
fight=${4:-}
if [[ -n $fight ]]; then
    if [[ -z ${classic:-} || $campaign_mode != classic || $pair == 1 || $practice == 1 || -n ${COOP_STREAM_FILE:-} ||
          ! $fight =~ ^[1-9][0-9]?$ || $fight -gt ${classic%%-*} ]]; then
        echo "Choose a valid fight in local Classic or Solo without scripted Practice." >&2
        exit 2
    fi
    extra+=(--setenv COOP_FIGHT "$fight")
fi
select_args=()
if [[ ${2:-} == --solo ]]; then
    extra+=(--setenv COOP_SOLO 1)
    if [[ ${5:-} =~ ^([0-9]|1[0-9]|2[0-5])/[1-9]$ ]]; then
        extra+=(--setenv COOP_RETURN_CPU "$5")
    fi
fi
if [[ -n ${classic:-} && $practice == 0 && -z ${COOP_STREAM_FILE:-} ]]; then
    if (( !pair )); then
        if [[ $classic == *-1v1 || $classic == *-outnumbered ]]; then
            if [[ ${COOP_HOME_PARENT:-} =~ ^[1-9][0-9]{0,9}$ ]]; then SELECT=native
            else SELECT=grid; fi
        fi
        SELECT=${SELECT:-doubles}
        if [[ ${COOP_RULE_PRESET:-} =~ ^(allstar|doubles|adventure|roguelike|bossrush)$ ]]; then
            extra+=(--setenv COOP_RULE_PRESET "$COOP_RULE_PRESET")
        fi
        if [[ ${COOP_RULE_MASK:-} =~ ^([0-9]|[1-9][0-9]|1[01][0-9]|12[0-7])$ ]]; then
            extra+=(--setenv COOP_RULE_MASK "$COOP_RULE_MASK")
        fi
    fi
    if [[ ${SELECT:-} == doubles || ( ${SELECT:-} == native && ${2:-} != --solo ) ]]; then
        extra+=(--setenv COOP_GAME_SELECT 1 --setenv COOP_TEAM_SELECT 1)
        select_args=(--game-select)
    elif [[ ${SELECT:-} == native ]]; then
        extra+=(--setenv COOP_GAME_SELECT 1)
        select_args=(--game-select)
    fi
fi
if ((practice)); then extra+=(--setenv COOP_PRACTICE 1); fi
if ((practice && !pair)) && [[ ${COOP_VIRTUAL:-} == 1 && ${COOP_TEST_STRIKE:-} == 1 ]]; then
    extra+=(--setenv COOP_TEST_STRIKE 1)
fi
if ((practice && !pair)) && [[ ${COOP_VIRTUAL:-} == 1 && ${COOP_FINALE_REHEARSAL:-} == 1 ]]; then
    extra+=(--setenv COOP_FINALE_REHEARSAL 1)
fi
if ((practice && !pair)) && [[ ${COOP_VIRTUAL:-} == 1 && ${COOP_FULL_REHEARSAL:-} == 1 && -n ${classic:-} ]]; then
    extra+=(--setenv COOP_FULL_REHEARSAL 1)
    if [[ ${COOP_SOLO_REHEARSAL:-} == 1 ]]; then extra+=(--setenv COOP_SOLO 1); fi
fi
if ((pair)); then extra+=(--setenv COOP_PAIR 1); fi
network=(--)
if [[ -n ${COOP_NATIVE_SEAT:-} ]]; then
    [[ $pair == 1 && $COOP_NATIVE_SEAT =~ ^[01]$ && -z ${COOP_LINK:-} ]] || exit 2
    extra+=(--setenv COOP_NATIVE 1 --setenv YOUGAME_AGENT_COPY 1 --setenv COOP_NATIVE_SEAT "$COOP_NATIVE_SEAT")
    network=(--ro-bind "$PWD/tools/native/relay.py" /relay.py -- /usr/bin/python3 -I /relay.py "$COOP_NATIVE_SEAT")
elif ((pair)); then
    extra+=(--setenv MELEE_NO_GC_ADAPTER 1)
fi
if [[ -n ${COOP_LINK:-} ]]; then
    [[ $pair == 1 && ${COOP_VIRTUAL:-} == 1 && $COOP_LINK =~ ^(regional|rough)$ ]] || {
        echo "Simulated links require the virtual two-window test" >&2; exit 2;
    }
    network=(--uid 0 --gid 0 --cap-add CAP_NET_ADMIN --cap-add CAP_SETPCAP
             --ro-bind "$PWD/tools/arena_network.py" /network.py
             --setenv COOP_NETNS isolated -- /usr/bin/python3 -I /network.py "$COOP_LINK")
fi
records_root=${LAST_HEART_RECORDS_ROOT:-"$PWD/.local"}
mkdir -p "$records_root/arena"
out=$(mktemp -d "$records_root/arena/play.XXXXXX")
echo "Local co-op logs: $out"
# Register only a live, visible campaign seat, before any output exists.
if [[ -z ${COOP_FRONT_DIR:-} && -n ${classic:-} && -z $fight && $practice == 0 && ${COOP_VIRTUAL:-} != 1 && -z ${COOP_STREAM_FILE:-} &&
      ( $pair == 0 || -n ${COOP_NATIVE_SEAT:-} ) ]]; then
    mode=local
    if [[ ${2:-} == --solo ]]; then mode=solo
    elif [[ ${COOP_NATIVE_SEAT:-} == 1 ]]; then mode=guest
    elif ((pair)); then mode=native
    fi
    best=$(python3 tools/records.py --data-dir "$records_root" --lobby --register "$out" "$classic" "$mode" || true)
    if [[ $best =~ ^([0-9]+)\|([0-9]+)\|(.*)$ ]]; then
        medals=${BASH_REMATCH[1]}
        extra+=(--setenv COOP_TROPHIES "$medals" --setenv COOP_FIGHTER_CLEARS "${BASH_REMATCH[2]}"
                --setenv COOP_BEST "${BASH_REMATCH[3]}")
        # A first Run can unlock a sky before the process exits.
        sky="$records_root/records/sky"
        if [[ ! -L $sky ]] && { [[ -f $sky ]] || (set -C; printf 0 >"$sky"); }; then
            extra+=(--bind "$sky" /sky --setenv COOP_SKY /sky)
        fi
    fi
fi
profile_args=()
if ((!pair)); then
    truncate -s 4096 "$out/seats"
    if [[ -z ${COOP_STREAM_FILE:-} ]]; then profile_args=(--local); fi
fi
# Exit 85 comes only from the visible local character-select shortcut.
# Preserve direct exec for native relay process ownership.
wrapper=(exec)
app_menu=0
if [[ -n ${classic:-} && $pair == 0 && $practice == 0 && -z ${COOP_STREAM_FILE:-} ]]; then
    wrapper=()
    extra+=(--setenv COOP_RETURN_RULES /work/0/reselect)
    if [[ ${COOP_HOME_PARENT:-} =~ ^[1-9][0-9]{0,9}$ ]]; then
        extra+=(--setenv COOP_APP_MENU 1)
    elif [[ ${COOP_APP_MENU:-} == 1 && ${SELECT:-} =~ ^(grid|doubles)$ && -e /proc/self/fd/8 ]]; then
        app_menu=1
        extra+=(--setenv COOP_APP_MENU 1)
    fi
fi
# The native invite stamp distinguishes this build from stock. Only
# single-machine practice can override the negotiated library choice.
engine=()
library="$PWD/.local/entities/game"
if [[ ${SANCTUARY:-} == walk && ( $pair == 1 || ${COOP_STAGE_OBJECTS:-1} == 1 ) &&
      -f $library/melee_game.so && -f $library/melee_game.snapexcl ]]; then
    if [[ -n ${COOP_FRONT_DIR:-} && -d $COOP_FRONT_DIR && $pair == 0 && -n ${COOP_HOME_PARENT:-} ]]; then
        extra+=(--bind "$COOP_FRONT_DIR" /tmp/front --setenv COOP_FRONT 1)
        if [[ ${COOP_VIRTUAL:-} == 1 && ${LAST_HEART_TEST_OFFLINE:-} == 1 && ${COOP_TEST_OPENER:-} == 1 ]]; then
            extra+=(--setenv COOP_TEST_OPENER 1)
        fi
        if [[ -n ${COOP_DISPLAY_DIR:-} && -d $COOP_DISPLAY_DIR ]]; then
            extra+=(--bind "$COOP_DISPLAY_DIR" /tmp/display)
        fi
        if [[ ${COOP_CONTINUOUS:-1} == 1 && -f ${host%/*}/liblast_heart_seat.so &&
              -f $library/../second/melee_game.so && -f $library/../second/melee_game.snapexcl ]]; then
            profile_args+=(--quick)
            if [[ ${COOP_SESSION_PIPE:-} == 1 ]]; then
                network=(--ro-bind "$PWD/tools/native/relay.py" /relay.py -- /usr/bin/python3 -I /relay.py session)
                mkdir -p "$records_root/records"
                [[ ! -L "$records_root/records" ]] || exit 2
                extra+=(--setenv COOP_SESSION_PIPE 1 --setenv PYTHONHOME /usr
                        --setenv PYTHONDONTWRITEBYTECODE 1 --setenv PYTHONNOUSERSITE 1
                        --ro-bind "$PWD/tools" /engine --bind "$records_root/records" /profile/records
                        --setenv COOP_VIRTUAL "${COOP_VIRTUAL:-0}")
                touch "$COOP_FRONT_DIR/embedded"
                extra+=(--setenv COOP_TROPHIES 0 --setenv COOP_SKY /profile/records/sky)
            elif [[ ${COOP_VIRTUAL:-} != 1 ]]; then
                mkdir -p "$records_root/records"
                sky="$records_root/records/sky"
                if [[ ! -L $sky ]] && { [[ -f $sky ]] || (set -C; printf 0 >"$sky"); }; then
                    extra+=(--bind "$sky" /sky --setenv COOP_SKY /sky)
                fi
                extra+=(--setenv COOP_TROPHIES 0)
            fi
            engine+=(--ro-bind "$library/../second/melee_game.so" /seat/melee_seat.so
                     --ro-bind "$library/../second/melee_game.snapexcl" /seat/melee_seat.snapexcl)
            extra+=(--setenv COOP_CONTINUOUS 1 --setenv GLIBC_TUNABLES glibc.rtld.optional_static_tls=32768
                    --ro-bind "${host%/*}/liblast_heart_seat.so" /liblast_heart_seat.so)
        fi
    fi
    engine+=(--ro-bind "$library/melee_game.so" /game/melee_game.so
            --ro-bind "$library/melee_game.snapexcl" /game/melee_game.snapexcl)
fi
if [[ -n ${COOP_FRONT_DIR:-} && $pair == 0 ]]; then
    # Import prior standalone sessions once before entering the limited profile
    # mount. The embedded worker manages its own scores and Career from there.
    PYTHONPATH=tools python3 - "$records_root" "$COOP_FRONT_DIR" <<'PROFILE'
from pathlib import Path
import sqlite3
import sys

data, front = map(Path, sys.argv[1:])
try:
    if not (front/"embedded").exists():
        from launcher.home import career_text
        (front/"career").write_text(career_text(data))
    elif any((data/"arena").glob("play.*/career")):
        from records import main_view
        main_view(data, lobby=True)
except (OSError, sqlite3.Error, ValueError):
    print("Could not import previous campaign records", file=sys.stderr)
PROFILE
fi
for i in ${COOP_NATIVE_SEAT:-0 1}; do
    python3 tools/native/seat.py "$out/$i" "$i" "$practice" "${select_args[@]}" "${profile_args[@]}"
    if ((!pair)); then select_args=(); fi  # dedicated clients may use a scripted partner
done
status=0
"${wrapper[@]}" bwrap --die-with-parent --new-session --unshare-all --clearenv \
    --ro-bind /usr /usr --symlink usr/bin /bin --symlink usr/lib /lib --symlink usr/lib /lib64 \
    --ro-bind /etc/fonts /etc/fonts --ro-bind /etc/ld.so.cache /etc/ld.so.cache \
    --proc /proc --dev /dev --tmpfs /tmp --tmpfs /dev/shm "${extra[@]}" \
    --ro-bind "$game" /game "${engine[@]}" --ro-bind "$disc" /disc.iso \
    --bind "$out" /work --chdir /work --setenv PATH /usr/bin --setenv HOME /tmp \
    --setenv MELEE_PRO_AI_NO_DOWNLOAD 1 \
    --setenv LANG C.UTF-8 --setenv MELEE_ARENA_NO_VIEWER 1 \
    --ro-bind "$host" /game/melee_source --ro-bind "$PWD/.local/deps/usr/lib" /deps \
    --tmpfs /game/lib "${pilot_mounts[@]}" --setenv LD_LIBRARY_PATH /deps:/seat --setenv COOP_WINDOW 1 \
    --setenv MELEE_ARENA_TEST_PLAN 'cpu:0:0-2-5,cpu:0:1-20-5,doubles:0' \
    --setenv COOP_PROBE duo "${network[@]}" /bin/bash -eu -c '
    if [[ -n ${COOP_NETNS:-} ]]; then
        grep ^Cap /proc/self/status > /work/caps
        tc -j -s qdisc show dev lo > /work/before.json
    fi
    for i in ${COOP_NATIVE_SEAT:-0 1}; do
        if [[ -n ${COOP_CONTINUOUS:-} && $i == 1 ]]; then continue; fi
        d=/work/$i
        (
            cd "$d"
            if [[ $i == 1 && -z ${COOP_NATIVE:-} ]]; then unset COOP_TROPHIES COOP_FIGHTER_CLEARS COOP_BEST COOP_SKY; fi
            size=1152x648
            if [[ -n ${COOP_STREAM:-} ]]; then size=960x540; fi
            if [[ -n ${COOP_PAIR:-} ]]; then
                size=896x504
                if [[ $i == 1 ]]; then
                    export COOP_GUEST=1
                    if [[ -z ${COOP_NATIVE:-} ]]; then export SDL_AUDIODRIVER=dummy; fi
                fi
            fi
            args=(--true-widescreen=fit --sharpness 0.28 --window "$size" --scale "$COOP_RENDER_SCALE" --volume "${COOP_VOLUME:-35}")
            if [[ $i == 1 && -z ${COOP_PAIR:-} ]]; then
                export COOP_GUEST=1 MELEE_NO_GC_ADAPTER=1 SDL_AUDIODRIVER=dummy
                args=(--headless --hidden --volume 0)
            fi
            if [[ -n ${COOP_HOME_PARENT:-} && ( $i == 0 || -n ${COOP_NATIVE:-} ) ]]; then
                export COOP_HOME=1 YOUGAME_EMBED=1 YOUGAME_EMBED_PARENT="$COOP_HOME_PARENT"
            fi
            if [[ $i == 0 && ${COOP_FULLSCREEN:-} == 1 ]]; then args+=(--fullscreen); fi
            if [[ ${COOP_TEST_AUDIO:-} == 1 && $i == 0 ]]; then
                export SDL_AUDIODRIVER=disk SDL_DISKAUDIOFILE="$d/mix.raw"
                args+=(--audio-dump "$d/effects.wav")
            fi
            exec /game/melee_source --iso /disc.iso "${args[@]}" \
                --script "$d/input.txt" --replay-dir "$d" --log-file "$d/port.log" \
                --user-dir "$d/user" --settings-path "$d/settings.ini" --load-settings --time-base 1 \
                --arena-test "$i/2/44000"
        ) > "$d/output" 2>&1 &
        pids[$i]=$!
    done
    trap "kill ${pids[*]} 2>/dev/null || true" EXIT
    wait -n "${pids[@]}"
    if [[ -n ${COOP_NETNS:-} ]]; then tc -j -s qdisc show dev lo > /work/after.json; fi' || status=$?
if ((status == 87)) && [[ -n ${COOP_HOME_PARENT:-} && $pair == 0 ]]; then exit 0; fi
if ((status == 87 && app_menu)); then
    # Both private seats are gone. Only the desktop launcher reads this reply.
    echo menu >&8
    exit 0
fi
if ((status == 86)) && [[ ${2:-} == --solo && ${SELECT:-} == native ]]; then
    if [[ -n ${COOP_HOME_PARENT:-} ]]; then exit 0; fi
    # Reuse the resolved seed even if the launch requested a random route.
    export SELECT=grid
    exec "$0" "$disc" --solo "$classic" "$fight" "${5:-}"
fi
if ((status == 85)); then
    # Validate the new route and optional fight through the usual launch
    # path. Reuse the applied seed even if the first launch shuffled it.
    if [[ -f "$out/0/reselect" ]] && read -r spec selected cpu level partner preset mask < "$out/0/reselect"; then
        if [[ $selected == 0 ]]; then selected=""; fi
        export PARTNER="${partner:-cpu}" COOP_RULE_PRESET="$preset" COOP_RULE_MASK="$mask"
        exec "$0" "$disc" "$2" "$spec" "$selected" "$cpu/$level"
    fi
    if [[ -n $fight ]]; then exec "$0" "$disc" "$2" "$classic" "$fight"; fi
    exec "$0" "$@"
fi
exit "$status"
