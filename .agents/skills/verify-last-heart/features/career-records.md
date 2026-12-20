# Career & Records

Players review their career totals, mode breakdowns (Classic, Adventure, Roguelike, Boss Rush), medals, cleared finales, 26-fighter Clear Wall, personal bests, recent runs, and unlockable Sanctuary skies in the Career Dashboard, in-game Trophy Room, and `make records` CLI — for Solo, Couch, and both Host and Guest in online co-op.

## Sub-features

- `career.solo` — `record: v13` adds `solo_format` after the v12 fields. Zero means doubles, 1 means Solo (1v1) and 2 means Solo (Outnumbered). True Solo cards show only P1.
- `career.modes`: Tracks confirmed runs across Classic, Adventure, Boss Rush and Roguelike (including winning Roguelike builds/relics).
- `career.guest`: Online co-op guests record their own confirmed runs locally without inheriting the host's database.
- `career.dashboard`: Career modal displays totals, campaign breakdown, medals, Fighter Clear Wall, unlocked Sanctuary skies, and replayable recent runs.
- `career.sky`: Selecting an unlocked sky updates `records/sky` and persists across reload; locked skies are rejected.

## How to get to it (user POV)

- Click `Career` in the top bar of the launcher from Home or Lobby. Use L/R or Page Up/Page Down to move between Overview, Clear Wall and Skies & History.
- Hold `Z` (keyboard `Q`) on the in-game character select screen to open the Trophy Room (`Medals & Finales` / `Fighter Clear Wall`) and tap `X` to cycle unlocked skies.
- Select **View Run Card** for the latest result. Under **Skies & History**, use **Run Card** on a recent Run, then **Copy Run Card**.

## Driving it with Playwright (`verify_harness.py`) and CLI

Preconditions: Isolated launcher running (`verify_harness.py launch` + `doctor`) and `make test` built.

- **Seeded isolated Career modal:** Run `.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py drive --run-id "$RUN_ID" --flow career-records`. Expect `career.png`, `career-wall.png`, `career-history.png`, `career.cli.txt` and `career.records.json` with HTTP 200 and zero console errors.
- **Mixed v13 and v12 fixture** — Check four campaign tiles, one clear and seven wins each. All nine medals including Boss Slayer and all three finales should be gold. The Adventure retry earns Comeback. The guest Roguelike clear pairs Vampire Fang and Blood Oath for Crimson Pact.
- **1P Run Card** — From Overview, open View Run Card for the latest v13 Classic clear. In `career-solo.png` and `career-solo-1040.png`, verify Solo (1v1), Fox with 10 KOs, 7 saved and a Run Code starting with `LHRUN.4.`. Require no P2 in the row, preview or clipboard. Compare copied text with API cardText. Load Seed restores Partner None and Pure 1v1. Unit tests also cover Solo (Outnumbered).
- **Team Stats and Run Cards** — Inspect `career-card.png` and `career-card-1040.png`. Check both players’ KOs, damage dealt and taken, deaths and attempts survived (saved), Co-MVPs, Cursed Clear, build and seed. At each size the flow opens the guest Roguelike card in History, compares the preview to API cardText, clears the browser clipboard and checks the exact Copy Run Card result including the Run Code. History scrolls vertically. Require zero viewport clipping and console errors.
- **Automated records + awards parity:** Run `PYTHONPATH=tools .local/remote-env/bin/python -m unittest tests/test_records.py` and `./build/test-awards`. Expect all tests to pass covering Classic, Adventure, Roguelike, Boss Rush, guest tracking, Fighter Clear Wall, and sky unlocks.
- **Read-only CLI check:** Run `python3 tools/records.py --data-dir "/tmp/last-heart-verify-$RUN_ID/data"` against the seeded temp root to verify formatted output matches `/api/records`.

## Gotchas

- Never run destructive tests against `.local/records/classic.sqlite` — that holds the user's real career history.
- Practice fights (`FIGHT=N`), rehearsed tests, and unconfirmed/synthetic logs must never earn career credit.
