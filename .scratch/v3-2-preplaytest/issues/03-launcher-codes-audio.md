# Shareable Run Codes, Daily Challenge, Launcher Chimes, Pad Tester and One-Click Report

Status: resolved
Blocked by: none

## Acceptance checks

1. `tools/launcher/modes.py`, `tools/launcher/server.py`, `tools/launcher/session.py`, and `tools/launcher/ui/index.html` support copyable/pasteable full-config Run Codes (`LHRUN-...` carrying mode, length, difficulty, stages, rivals, items, lineup, goals, finale, special/twists, and seed) that apply atomically and sync to the connected peer.
2. A **Daily Challenge** button loads a deterministic UTC date-seeded featured gauntlet (rotating fun All-Star/Roguelike/Chaos combos) with one click.
3. Web Audio chimes (with a Setup mute toggle, zero external assets) play when a peer joins a room, readies up, or launches.
4. Setup includes a **Live Controller Tester** pill showing active Gamepad/GC stick & button input before launching Melee.
5. A **Save Playtest Report** button (`POST /api/report`) invokes `tools/playtest_report.py` on the latest local session and writes `Last-Heart-Report.txt` cleanly with user-facing confirmation.
6. `tests/test_launcher.py` and `tests/launcher_ui.cjs` (Node + Chromium DOM) pass with 0 skips.

## Comments

- The 42-character `LHRUN.1.` format packs all normalized settings, twist mask and seed with a CRC32 checksum. Copying a random Run pins one host draw for both players. The UTC rotation covers Chaos All-Star, Roguelike Combat Builds, Blitz + Hyper Sprint and Adventure Boss Duo.
- Two local WebRTC clients verified host and guest copies, settings and Daily sync, guest restrictions and readiness. Chromium with simulated gamepads, clipboard and Web Audio verified navigation, paste, mute, controller input isolation and report feedback. Report fixtures covered Linux seats, Windows split logs, and the extracted source kit with Windows paths simulated.
- `PATH="$PWD/.local/remote-env/bin:$PATH" make -j4 test test-pads test-desktop-pads test-classic-room` passed with 235 Python tests, zero skips, 1,054 HUD frames, 44 simulated room cases and five desktop scenarios. A separate 5,000-code round-trip check matched 15,000 native specs and rejected 5,000 single-character mutations.
- `git diff --check` and `python3 tools/next.py` passed. No physical pad, listening session, remote peers, native Windows execution or upstream/Windows rebuild.
