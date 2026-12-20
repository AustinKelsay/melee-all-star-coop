# Spike 2 — Career, Team Stats, Run Cards and Boss Rush launcher

Status: resolved
Blocked by: none

Players can launch Boss Rush from any lobby and share the results of a recorded Run from Career. Work is uncommitted on `feat/v4-0-release` at `b455547` for Neon's audit.

## Career and API

- `tools/records.py` stores all 39 v12 integers in the existing SQLite payload. Legacy widths and the v10/v11 limit of 16 upgrade bits stay intact. Missing v12 scores retain picks and contribute no stats. Victory credit stays separate from picks, and Solo credits P1 only. Boss Slayer restores bit 11.
- The existing authenticated `GET /api/records` returns four campaigns, nine medals and up to ten recent Runs. Each entry includes `teamStats` with `p1`, `p2` and `totals`, plus `highlights`, `build`, `runCard` and `cardText`. The card includes the team, mode, outcome, attempts, fighters, stats, build, seed, Run Code and copy text. `latestRunCard` is the newest card or null.
- Valid attempts include losses and retries. Saved counts attempts survived. Partial totals show their coverage. Result-screen badges require complete scores and a victory or progress past fight one. Clean Sweep and Cursed Clear use the confirmed result. A surviving nonfinal record reads “Incomplete” because the log cannot distinguish a pause from abandonment.
- Every Roguelike Run uses its last confirmed mask. Winning builds share the same decoder for 24 upgrades, four cursed relics and nine synergies.

## Launcher

- `tools/launcher/modes.py` and `tools/launcher/session.py` add the fifth mode, real Boss Rush preset, fixed Captains and Boss Duo rules, All Eligible boss AI and updated campaign descriptions. Switching into Boss Rush defaults to seven fights. Leaving it restores the destination length. Explicit 7, 13 and 25 choices take precedence. The mode is appended to the Run Code choices. Omitted v1/v2 fields keep their original wire defaults.
- `tools/launcher/ui/index.html` keeps Play and Ready unchanged. Career offers View Run Card and a four-campaign, nine-medal Overview. Skies & History shows the two players' stats, highlights and build chips. Guests can preview and copy cards while Load Seed remains host-only online. Clipboard denial selects the plain text for manual copying.
- Existing code in `tools/launcher/server.py`, `tools/arena/play.sh` and `tools/native/windows.py` already forwards the summary, allows the preset and passes the settings to both seats. No edits were needed in those files.

## Changed files

- `tools/records.py`
- `tools/launcher/modes.py`
- `tools/launcher/session.py`
- `tools/launcher/ui/index.html`
- `tests/test_records.py`
- `tests/test_launcher.py`
- `tests/launcher_ui.cjs`
- `.scratch/v4-0-release/issues/02-career-ui.md`

## Verification on 2026-12-20

- `PYTHONPATH=tools python3 tests/room_records.py` passed against Spike 1's existing paired logs. Reimporting the paired Boss Rush log into separate temporary host and guest careers gave matching stats, seven wins in eight attempts, one clear, Boss Slayer and a Run Code that reproduced the original spec with the Plus roster.
- `bwrap --ro-bind / / -- python3 tools/records.py` reported 75 wins, 2 clears and 13 bonus Hearts. All write tests used disposable data.
- Ran the existing `./build/test-partner` directly, then `PATH="$PWD/.local/remote-env/bin:$PATH" make test` with `MAKEFLAGS=--old-file=test-partner` to prevent its unconditional rebuild. The native checks, 2,452 HUD frames and all 318 Python tests passed with zero skips. The suite creates its own temporary offline rehearsal helper. No installed game, build binary or distribution ZIP was rebuilt.
- Headless Chromium passed at 1040×760, 1024×600, 1280×720 and 1280×800. Tests covered mode cycling and fit, the full relic and synergy list, keyboard and simulated GameCube traversal, scrolling, exact clipboard text, denial fallback, guest restrictions and browser errors. Two local WebRTC peers agreed on Boss Rush launch settings. Linux sandbox arguments and Windows command construction used test doubles.
- `python3 tools/next.py` and `git diff --check` passed. Physical controllers, Windows execution and remote multiplayer remain untested. No live Career or launcher preference writes.
