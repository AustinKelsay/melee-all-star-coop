# Play the full campaign with a remote second controller

Status: resolved

Blocked by: 06

## Acceptance checks

- Start one private hosted game. The Windows player needs a browser and a private invitation.
- Show only the game and send game sound. The guest controls only P2, including the lobby, combat, Heart and retry. Clear stale controls.
- Exercise the real stream and both seats on an isolated test display. Record the limits of this test and instructions for two people.

## Comments

2026-12-11 — Added [streamed play](../../../docs/remote.md) and a guest-only ZIP. Each session has a fresh WebRTC peer and exchanges an invite and reply privately. The default mode uses public STUN. The test runs used LAN mode without STUN. The game retains its private sandbox. A separate temporary file outside the session logs carries game audio, the game back buffer and P2 inputs.

- `make test`, `make test-pads`, `node tests/adapter.cjs` and `tools/arena/build.sh` passed. Checked that stale input expires, reordered or malformed packets are ignored and adapter buttons, sticks, triggers and reconnect map correctly.
- `PYTHONPATH=tools .local/remote-env/bin/python -m remote.check` tested a Chromium guest from the ZIP against the real Linux game on Xvfb. Both recordings agreed, including 127 simultaneous frames of opposite stick movement after P2 selected a different fighter. The browser received game video and non-silent audio. A separate `--practice` run opted into Clean Sweep, split votes, agreed to heal P1, verified 0% and 8% in the next fight, finished and retried.
- `--adapter` exercised the guest page's WebUSB code with synthetic port-four reports. The first disconnect check hit a test cleanup error when the virtual display had already closed. Closing the test display connection before ending the guest session fixed it. A fresh run showed 135 frames of opposing movement and the host stopped on guest departure.
- `tools/remote/regional.sh --practice --adapter` passed with a dummy interface and netem in a disposable namespace. The browser reported 43 ms round trip, the queue recorded 33,826 packets sent and 146 drops. Both campaign recordings agreed on the heal, second match and fresh opener. The guest decoded 1,211 video frames plus audio before the intentional disconnect.
- These are local software-rendered tests. The game runs twice on the Linux host. The stream adds input and display delay. Neither a physical Windows adapter nor two independent internet connections were available. No live profiles, public matchmaking, relay service or host network changes were used. The [native two-machine test](../../platform/issues/01-arena.md) stays open.
- The final manual-combat `tools/remote/regional.sh --adapter` run showed 134 simultaneous frames of opposite movement, decoded audio and video and a 40 ms round trip with 74 drops. The local couch regression `python3 tools/arena_window.py play` also passed. The disconnect tests intentionally expect the launcher to exit with a guest-disconnected message and Make to report a nonzero status.
