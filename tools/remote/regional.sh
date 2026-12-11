#!/usr/bin/env bash
# Only WebRTC traverses this test link. The game still has its own loopback.
set -euo pipefail
cd "$(dirname "$0")/../.."
export PYTHONPATH=tools NATIVE_PROFILE=regional
if [[ ${1:-} == native* ]]; then export NATIVE_PROFILE=rough; fi
# No interfaces from the parent namespace exist below. A dummy address lets
# Chromium gather ICE candidates without contacting any external service.
unshare --user --map-current-user --keep-caps --net -- bash -euc '
    ip link set lo up
    ip link add rtc0 type dummy
    ip addr add 192.0.2.42/24 dev rtc0
    ip link set rtc0 up
    ip route add default dev rtc0
    exec python3 -c "from arena_network import start; import sys; start(sys.argv[1], sys.argv[2:])" "$NATIVE_PROFILE" "$@"
' bash bash -euc '
    trap "tc -s qdisc show dev lo" EXIT
    if [[ ${1:-} == native* ]]; then
        python3 tools/arena_window.py "$1"
    else
        .local/remote-env/bin/python -m remote.check "$@"
    fi
' bash "$@"
