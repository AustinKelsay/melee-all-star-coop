#!/usr/bin/env bash
# Only WebRTC traverses this test link. The game still has its own loopback.
set -euo pipefail
cd "$(dirname "$0")/../.."
export PYTHONPATH=tools
# No interfaces from the parent namespace exist below. A dummy address lets
# Chromium gather ICE candidates without contacting any external service.
unshare --user --map-current-user --keep-caps --net -- bash -euc '
    ip link set lo up
    ip link add rtc0 type dummy
    ip addr add 192.0.2.42/24 dev rtc0
    ip link set rtc0 up
    ip route add default dev rtc0
    exec python3 -c "from arena_network import start; import sys; start(\"regional\", sys.argv[1:])" "$@"
' bash bash -euc '
    trap "tc -s qdisc show dev lo" EXIT
    .local/remote-env/bin/python -m remote.check "$@"
' bash "$@"
