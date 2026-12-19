# Launcher & Lobby

Players open **The Last Heart** from their desktop, pick how to play (Create Room, Join Room, Solo Run, Couch Co-op), choose a campaign mode, length, and difficulty, inspect or tune rules with plain-English explanations on every focused option, and share or load Run Codes and presets.

## Sub-features

- `launcher.home`: Four primary play actions (`Create Room`, `Join Room`, `Solo Run`, `Couch Co-op`) plus `Direct codes`, `Career`, and `Setup`, with live focus descriptions.
- `launcher.lobby`: Primary action (`Start Run` / `Ready Up`) first, followed by Mode, Length, Difficulty, `Rules`, and `Extras`.
- `launcher.rules`: Dedicated `Battles`, `Twists`, and `Match` tabs with live focus help text, default indicator, and `Reset Mode Rules`.
- `launcher.extras`: Run Code copy/paste, Daily Challenge, Boss Rush, Favorites, Presets, and Single-Fight Practice.
- `launcher.persistence`: Rule and mode edits persist to `launcher-prefs.json` in the active data directory.

## How to get to it (user POV)

- Launch **The Last Heart** from the desktop app menu (or `make launcher` / `Play.cmd` on Windows).
- Click or navigate with controller/keyboard from Home into `Solo Run`, `Couch Co-op`, `Create Room`, or `Join Room`.
- From the lobby, open `Rules` (`Y` or button) or `Extras`.

## Driving it with Playwright (`verify_harness.py`)

Preconditions: Isolated launcher started and verified with `verify_harness.py launch` and `verify_harness.py doctor`.

- **Home screen proof:** Run `.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py drive --run-id "$RUN_ID" --flow launcher-lobby`. Expect `01-home.png` and `01-home.aria.json` listing `Create Room`, `Join Room`, `Solo Run`, `Couch Co-op`, `Career`, and `Setup`.
- **Solo lobby + mode switch:** Flow clicks `Solo Run`, switches mode to `Roguelike`, and captures `02-lobby.png`. Expect `/api/state` to report `view: "lobby"` and `config.mode: "roguelike"`.
- **Rules tabs & explanations:** Flow clicks `#customize` and visits `#battle-tab`, `#twist-tab`, and `#match-tab`, capturing `03-rules-battles.png`, `04-rules-twists.png`, and `05-rules-match.png` with non-empty `#help` copy.
- **Extras & persistence:** Flow opens `#extras-button`, checks presets, practice, favorites and Run Code copy/apply, captures `06-extras.png`, and asserts `data/launcher-prefs.json` on disk stores `"mode": "roguelike"` with zero console/page errors.

## Gotchas

- Never navigate to `http://127.0.0.1:<port>/` without `?token=<token>` — requests without the session token intentionally return HTTP 403.
- Do not click `Start Run` inside headless verification unless a test `game_launcher` hook is injected; starting Melee requires a physical display and verified NTSC 1.02 ISO.
- Remember to also run `make test` (`test_launcher.py` + `tests/launcher_ui.cjs`) to verify gamepad navigation and WebRTC room sync.
