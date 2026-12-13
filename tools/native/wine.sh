#!/usr/bin/env bash
# Test the real Windows ZIP on a private X server and an isolated test network.
set -euo pipefail
cd "$(dirname "$0")/../.."
work="$PWD/.local/portable"
proton="${PROTON_ROOT:-$HOME/.local/share/Steam/steamapps/common/Proton - Experimental/files}"
if [[ ${1:-} != join ]]; then
    [[ ${1:-} == native || ${1:-} == native-live ]] || exit 2
    export COOP_WINE_TEST="$work/wine-data" NATIVE_PROFILE=regional PYTHONPATH=tools
    # Never let a previous build supply missing files or overwrite its evidence.
    mkdir -p "$work/sys" "$COOP_WINE_TEST/prefix/drive_c"
    kit=$(mktemp -d "$COOP_WINE_TEST/prefix/drive_c/Windows Guest.XXXXXX")
    export COOP_WINE_KIT="${kit##*/}"
    python3 -m zipfile -e dist/Last-Heart-Windows.zip "$kit"
    mkdir -p "$kit/App/.local/arena"
    cp --reflink=auto .local/arena/windows.zip "$kit/App/.local/arena/windows.zip"
    if [[ -n ${COOP_TEST_PLUS:-} ]]; then
        [[ ${COOP_CHECK_COMMANDS:-} == 1 ]]
        # Simulate dropping a separate folder onto Models.cmd. Do not place
        # any policy files inside the ZIP or the stock game folder.
        python3 - "$kit/Extra Models" <<'PYTHON'
from pathlib import Path
import shutil, sys
from native import pro_ai
folder=Path(sys.argv[1])
folder.mkdir()
for name in pro_ai.EXTRA:
    shutil.copyfile(pro_ai.PLUS / "ProAI" / name,folder / name)
PYTHON
    fi
    printf '127.0.0.1 localhost\n' > "$work/hosts"
    printf 'nameserver 127.0.0.1\n' > "$work/resolv.conf"
    printf '12341234123412341234123412341234\n' > "$work/machine-id"
    exec unshare --user --map-current-user --keep-caps --mount --net -- bash -euc '
        ip link set lo up
        ip link add rtc0 type dummy
        ip addr add 192.0.2.42/24 dev rtc0
        ip link set rtc0 up
        ip route add default dev rtc0
        mount -t sysfs -o ro sysfs .local/portable/sys
        exec python3 -c "from arena_network import start; import sys; start(sys.argv[1],sys.argv[2:])" "$NATIVE_PROFILE" python3 tools/arena_window.py "$1"
    ' bash "$1"
fi
[[ ${COOP_VIRTUAL:-} == 1 && ${COOP_WINE_TEST:-} == "$work/wine-data" ]]
[[ $COOP_WINE_KIT =~ ^Windows\ Guest\.[a-zA-Z0-9]{6}$ ]]
[[ $(ip -o link show | wc -l) == 2 ]]
ip -4 -o address show dev rtc0 | grep -q '192.0.2.42/24'
sandbox=(bwrap --unshare-all --share-net --new-session --die-with-parent --clearenv
    --ro-bind "$(realpath "${MELEE_DISC:-.local/disc.iso}")" /disc.iso
    --ro-bind "$work/mesa/usr" /mesa --setenv VK_DRIVER_FILES /mesa/share/vulkan/icd.d/lvp_icd.json
    --ro-bind "$work/hosts" /etc/hosts --ro-bind "$work/resolv.conf" /etc/resolv.conf
    --ro-bind "$work/machine-id" /etc/machine-id --ro-bind "$work/sys" /sys
    --ro-bind /usr /usr --symlink usr/bin /bin --symlink usr/lib /lib --symlink usr/lib /lib64
    --proc /proc --dev /dev --tmpfs /tmp --tmpfs /dev/shm
    --ro-bind /etc/fonts /etc/fonts --ro-bind /etc/ld.so.cache /etc/ld.so.cache
    --ro-bind "/tmp/.X11-unix/X${DISPLAY#:}" "/tmp/.X11-unix/X${DISPLAY#:}" --ro-bind "$XAUTHORITY" /tmp/auth
    --setenv DISPLAY "$DISPLAY" --setenv XAUTHORITY /tmp/auth
    --ro-bind "$proton" /wine --bind "$COOP_WINE_TEST" /work
    --chdir "/work/prefix/drive_c/$COOP_WINE_KIT" --setenv PATH /wine/bin:/usr/bin
    --setenv HOME /work --setenv WINEPREFIX /work/prefix --setenv WINEDEBUG -all
    --setenv WINEDLLOVERRIDES "mscoree,mshtml=" --setenv LD_LIBRARY_PATH /mesa/lib:/wine/lib/x86_64-linux-gnu
    --setenv LP_NUM_THREADS 4 --setenv VKD3D_DEBUG none --setenv LANG C.UTF-8 --)
if [[ ! -f $COOP_WINE_TEST/prefix/system.reg ]]; then
    "${sandbox[@]}" /bin/bash -ec 'wine wineboot -u; wineserver -w' </dev/null
fi
cp "$proton/lib/vkd3d/x86_64-windows/"*.dll "$COOP_WINE_TEST/prefix/drive_c/windows/system32/"
if [[ ${COOP_CHECK_COMMANDS:-} == 1 ]]; then
    "${sandbox[@]}" /wine/bin/wine cmd /d /c Check.cmd 'Z:\disc.iso' </dev/null >&2
    if [[ -n ${COOP_TEST_PLUS:-} ]]; then
        "${sandbox[@]}" /wine/bin/wine cmd /d /c Models.cmd "Extra Models" </dev/null >&2
    fi
    "${sandbox[@]}" /wine/bin/wine cmd /d /c Join.cmd 'Z:\disc.iso'
    "${sandbox[@]}" /wine/bin/wine cmd /d /c Report.cmd </dev/null >&2
    exit
fi
exec "${sandbox[@]}" /wine/bin/wine cmd /d /c Join.cmd 'Z:\disc.iso'
