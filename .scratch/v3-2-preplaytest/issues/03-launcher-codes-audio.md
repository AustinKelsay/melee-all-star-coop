# Shareable Run Codes, Daily Challenge, Launcher Chimes, Pad Tester and One-Click Report

Status: ready-for-agent
Blocked by: none

## Acceptance checks

1. `tools/launcher/modes.py`, `tools/launcher/server.py`, `tools/launcher/session.py`, and `tools/launcher/ui/index.html` support copyable/pasteable full-config Run Codes (`LHRUN-...` carrying mode, length, difficulty, stages, rivals, items, lineup, goals, finale, special/twists, and seed) that apply atomically and sync to the connected peer.
2. A **Daily Challenge** button loads a deterministic UTC date-seeded featured gauntlet (rotating fun All-Star/Roguelike/Chaos combos) with one click.
3. Web Audio chimes (with a Setup mute toggle, zero external assets) play when a peer joins a room, readies up, or launches.
4. Setup includes a **Live Controller Tester** pill showing active Gamepad/GC stick & button input before launching Melee.
5. A **Save Playtest Report** button (`POST /api/report`) invokes `tools/playtest_report.py` on the latest local session and writes `Last-Heart-Report.txt` cleanly with user-facing confirmation.
6. `tests/test_launcher.py` and `tests/launcher_ui.cjs` (Node + Chromium DOM) pass with 0 skips.

## Comments
