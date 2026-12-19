# Career & Records

Players review their career totals, mode breakdowns (Classic, Adventure, Roguelike), medals, cleared finales, 26-fighter Clear Wall, personal bests, recent runs, and unlockable Sanctuary skies in the Career Dashboard, in-game Trophy Room, and `make records` CLI — for Solo, Couch, and both Host and Guest in online co-op.

## Sub-features

- `career.modes`: Tracks confirmed runs across Classic, Adventure, and Roguelike (including winning Roguelike builds/relics).
- `career.guest`: Online co-op guests record their own confirmed runs locally without inheriting the host's database.
- `career.dashboard`: Career modal displays totals, campaign breakdown, medals, Fighter Clear Wall, unlocked Sanctuary skies, and replayable recent runs.
- `career.sky`: Selecting an unlocked sky updates `records/sky` and persists across reload; locked skies are rejected.

## How to get to it (user POV)

- Click `Career` in the top bar of the launcher from Home or Lobby. Use L/R or Page Up/Page Down to move between Overview, Clear Wall and Skies & History.
- Hold `Z` (keyboard `Q`) on the in-game character select screen to open the Trophy Room (`Medals & Finales` / `Fighter Clear Wall`) and tap `X` to cycle unlocked skies.
- Run `make records` (or `python3 tools/records.py`) in a terminal.

## Driving it with Playwright (`verify_harness.py`) and CLI

Preconditions: Isolated launcher running (`verify_harness.py launch` + `doctor`) and `make test` built.

- **Seeded isolated Career modal:** Run `.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py drive --run-id "$RUN_ID" --flow career-records`. Expect `career.png`, `career-wall.png`, `career-history.png`, `career.cli.txt` and `career.records.json` with HTTP 200 and zero console errors.
- **Automated records + awards parity:** Run `.local/remote-env/bin/python -m unittest tests/test_records.py` and `./build/test-awards`. Expect all tests to pass covering Classic, Adventure, Roguelike, guest tracking, Fighter Clear Wall, and sky unlocks.
- **Read-only CLI check:** Run `python3 tools/records.py --data-dir "/tmp/last-heart-verify-$RUN_ID/data"` against the seeded temp root to verify formatted output matches `/api/records`.

## Gotchas

- Never run destructive tests against `.local/records/classic.sqlite` — that holds the user's real career history.
- Practice fights (`FIGHT=N`), rehearsed tests, and unconfirmed/synthetic logs must never earn career credit.
