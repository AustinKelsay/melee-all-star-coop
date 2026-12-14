# Choose a Run by controller and stay together between games

Status: resolved
Blocked by: none

## Acceptance checks

Use the desktop shortcut, keyboard or browser gamepad to pick a mode and inspect the rules. Keep focus and drafts through live updates. Keep a private room open across game exits, failed launches and retries. Reject stale starts and prevent overlapping games. Close the server with its desktop window and keep the SDL and virtual controller paths available.

## Comments

Sprint D covers the launcher and private loopback checks. Native builds and live play remain separate.

2026-12-14 — Sprint D. The GUI now opens from the desktop by default. Its controls persist across live updates. Browser gamepads must return to neutral on each screen change. The host and guest keep the same WebRTC connection after a failed launch or manual return. The desktop server waits five seconds for the last event stream to reconnect before releasing the lock. With `--no-browser`, it stays up until explicit shutdown.

- `make test` passed, including 760 overlay frames and the Node test with simulated gamepad input and SSE in headless Chromium. System Python ran 218 tests with 10 skips.
- `make test-pads`, `make test-desktop-pads` and `make test-classic-room` passed with virtual inputs and 41 simulated room cases.
- `PYTHONPATH=tools .local/remote-env/bin/python -m unittest discover -s tests` passed all 218 tests without skips. Two local WebRTC peers used simulated games. One direct connection survived a host model failure, a guest spawn failure and two manual returns. Separate tests covered stale launches, double starts, cancellation during process creation and the authenticated return action.
- `bash -n tools/desktop/launch`, `node --check tests/launcher_ui.cjs` and desktop entry validation under a temporary XDG data directory passed. A temporary desktop fixture with a stand-in browser connected to the real launcher, checked the single-instance lock, closed the event stream and verified the process exited. The headless CLI stayed open until authenticated shutdown.
- `python3 tools/next.py` and `git diff --check` passed. No native application rebuild, Windows packaging, physical controller playtest, live game, remote internet session or Wine rollback rehearsal was performed. Window focus on return depends on the browser and compositor.
