# 26-Fighter Clear Wall and Post-Run MVP Awards

Status: resolved
Blocked by: none

## Acceptance checks

1. Local career records (`tools/records.py`, `tools/arena/probe.cpp`, `tools/arena/play.sh`, `tools/native/windows.py`) record the 26-bit fighter clear mask whenever a full Classic/All-Star/Doubles run is cleared on seat 0 (preserving 100% compatibility with existing `v4` records and passing `COOP_FIGHTER_CLEARS` into the host).
2. The in-game Trophy Room (`tools/arena/gallery.hpp`, `tools/arena/play.cpp`) supports flipping cleanly (Left/Right or L/R while holding Z) between Page 1 (Medals & Finales) and Page 2 (26-Fighter Clear Wall using `c.stock(...)` icons, gold-lit clears, and `X / 26 CLEARED` progress).
3. The Results / Victory screen (`tools/arena/results.hpp`) displays deterministic Post-Run MVP & Fun Awards derived purely from `v.score`, `v.review`, and `v.hearts` (*KO Leader* / *Co-MVPs*, *Damage Engine*, *Untouchable*, *Clutch Survivor*, *Heart Saver*) with zero network protocol changes.
4. `tests/test_records.py`, `tests/results.cpp`, `tests/controllers.cpp`, and `tests/hud.cpp` (all 4 resolutions, zero overlap/clipping) pass cleanly.

## Comments

- Full Classic victories append locked menu IDs to local v8 events. The existing SQLite text payload reads v1–v7 unchanged. Solo credits P1 only. Couch and rollback credit both humans on the host. No packet changes.
- Hold Z (Q or couch P2 O) and tap left/right or a trigger. R retains its map shortcut alone and turns pages with Q. The wall mirrors the 7–7–7–5 roster. Scoreboard rules are in [Classic records](../../../docs/records.md).
- Passed `PATH="$PWD/.local/remote-env/bin:$PATH" make -j4 test test-pads test-desktop-pads test-classic-room` with 229 Python tests, 972 HUD frames, 44 simulated room cases and five desktop input scenarios. Both pages and results passed spacing and clipping checks at 1280×720, 1920×1080, 960×720 and 640×480.
- Imported 30 simulated Classic histories into a temporary database. Each produced one v8 victory. Verified Solo P1-only restoration through the Linux lobby block and mocked Windows launch paths. `git diff --check`, `bash -n tools/arena/play.sh` and `python3 tools/next.py` passed. No upstream or Windows rebuild, physical pad session or remote playtest.
