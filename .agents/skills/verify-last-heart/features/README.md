# The Last Heart verification map

This directory is the maintained source for verifying user-facing behavior of **The Last Heart** (Melee All-Star Co-op). Read this index before driving the app, then follow the matching feature file.

## Baseline preconditions

- Launch an isolated launcher instance with `verify_harness.py launch --run-id "$RUN_ID"` (uses `--port 0 --no-browser --data-dir /tmp/last-heart-verify-$RUN_ID/data`).
- Run `verify_harness.py doctor --run-id "$RUN_ID"` and require `ok: true` with `data_dir_isolated: true` and `matches_launch_head: true`.
- Never drive an existing user launcher window or mutate `.local/records/classic.sqlite` or `.local/launcher-prefs.json`.
- For C++ headless HUD and engine checks, build via `make test` first.

## Driving conventions

- Drive browser flows through Playwright (`verify_harness.py drive`) using accessible roles/names and stable IDs—never screen coordinates.
- Drive CLI/engine checks using the repo's real commands (`make test`, `make test-hud`, `make pro-ai-check`, `python3 tools/records.py --data-dir "/tmp/last-heart-verify-$RUN_ID/data"`).
- Always run `verify_harness.py cleanup --run-id "$RUN_ID"` after both passing and failing runs; cleanup removes scratch data and terminates only the launched PID while preserving `/tmp/last-heart-verify-$RUN_ID/proof/`.

## Proof and skip reporting

- UI proof includes full-viewport screenshots (`*.png`), visible ARIA/DOM snapshots (`*.aria.json`), `/api/state` snapshots (`*.state.json`), and zero console/page errors.
- Mutation proof verifies read-back from disk (`launcher-prefs.json` or SQLite DB) or a second read-only API call.
- Distinguish offline tests, headless overlay checks, isolated launcher flows, and real two-computer live playtests—never claim a skipped live-hardware check as verified.

## Feature entry contract

Each feature file starts with an H1 title and one paragraph describing the user-visible behavior, followed by exactly four H2 sections: `Sub-features`, `How to get to it (user POV)`, `Driving it with <harness>`, and `Gotchas`.

## Features

- [Launcher & Lobby](./launcher-lobby.md) covers Home choices, True Solo · Pure 1v1, Classic Outnumbered, AI partners, Couch and Online lobbies, five modes including Boss Rush, Length and Difficulty, Rules tabs with live explanations, and Extras (Run Codes, presets, favorites, Daily Challenge).
- [Career & Records](./career-records.md) covers Career Dashboard, four campaigns including Boss Rush, guest credit, nine medals, v13 Team Stats and 1P Run Cards with `LHRUN.4`, Fighter Clear Wall, Sanctuary skies, and CLI parity.
- [Pro AI & Model Packs](./pro-ai-and-packs.md) covers Base/Plus/Boss Pro AI pack verification, one-click installation, RL Boss policies, and Doubles AI partner/rival coordination.
- [In-Game Menus & HUD](./in-game-menus-and-hud.md) covers headless C++ rendering across six resolutions for the native Doubles roster Info screen, 1P Sanctuary, Adventure forks, solo and doubles Roguelike shops, Cursed Altars, Relic Forge and the Results Run Card.
- [Updater & Windows Kit](./updater-and-windows-kit.md) covers launcher version checks, release updates, and the packaged Windows guest ZIP.
