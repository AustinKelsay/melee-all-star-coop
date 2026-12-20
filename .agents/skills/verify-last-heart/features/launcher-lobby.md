# Launcher & Lobby

Players open **The Last Heart** from their desktop, pick how to play (Create Room, Join Room, Solo Run, Couch Co-op), choose a campaign mode, length, and difficulty, inspect or tune rules with plain-English explanations on every focused option, and share or load Run Codes and presets.

## Sub-features

- `launcher.home`: Four primary play actions (`Create Room`, `Join Room`, `Solo Run`, `Couch Co-op`) plus `Direct codes`, `Career`, and `Setup`, with live focus descriptions.
- `launcher.lobby`: Primary action (`Start Run` / `Ready Up`) first, followed by Mode (All-Star, Doubles, Adventure, Roguelike or Boss Rush), Length, Difficulty, `Rules`, and `Extras`.
- `launcher.solo` — Solo Run starts in True Solo · Pure 1v1. With Partner set to None (Solo), choose Classic Outnumbered for 1v1 → 1v2 → 1v3. CPU or Pro switches to doubles.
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
- **Solo lobby + mode switch:** Start with a fresh data directory. Check `02-solo.png` and its state for True Solo · Pure 1v1. The flow switches mode to `Roguelike`, and captures `02-lobby.png`. Expect `/api/state` to report `view: "lobby"` and `config.mode: "roguelike"`.
- **Rules tabs & explanations:** Flow clicks `#customize` and visits `#battle-tab`, `#twist-tab`, and `#match-tab`, capturing `03-rules-battles.png`, `04-rules-twists.png`, and `05-rules-match.png` with non-empty `#help` copy.
- **Battle rules** — The same flow changes RL Bosses through Off, Bosses Only and All Eligible and Pro Speed through Chill (26f–22f), Standard (22f–18f) and Fast (20f–18f). Check the focused help in `03-boss_mode-*.png`, `03-pro_speed-*.png` and `03-team-attack.png`. Team Attack is disabled in Pure 1v1. Check the doubles explanation in `05-pro-team-attack.png`. Inspect `03-rules.state.json` for All Eligible and Fast. Reset must restore Bosses Only and Standard.
- **Rules → Match** — Check `05-rules-match.png` for None (Solo) and Pure 1v1. In `05-outnumbered.png`, Enemy Scaling shows Classic Outnumbered. In `05-pro.png` and `05-cpu.png`, Partner Fighter and Partner Level replace scaling. Pro fixes the level and shows D-pad tactics for trained fighters (Left Split, Right Focus, Up Protect, Down Safe) or CPU 7 fallback. CPU unlocks the level. Switching back to None restores Outnumbered in `05-none.png`.
- **Extras & persistence:** Flow opens `#extras-button`, checks presets, practice, favorites and True Solo `LHRUN.4` copy/apply, captures `06-extras.png`, and asserts `data/launcher-prefs.json` on disk stores `"mode": "roguelike"` with zero console/page errors.

- **Boss Rush** — After checking saved Roguelike preferences, advance Mode once. Compare `07-boss-rush.state.json` with `07-boss-rush.png`. Require `mode=bossrush`, `length=7`, `lineup=captains`, `finale=boss` and `boss_mode=all`.

Every capture includes a 1040×760 image with the `-1040` suffix and a 1280×800 image. Require empty `console_errors` and `viewport_clipping` arrays in `summary-launcher-lobby.json`.

## Gotchas

- Never navigate to `http://127.0.0.1:<port>/` without `?token=<token>` — requests without the session token intentionally return HTTP 403.
- Do not click `Start Run` inside headless verification unless a test `game_launcher` hook is injected; starting Melee requires a physical display and verified NTSC 1.02 ISO.
- Remember to also run `make test` (`test_launcher.py` + `tests/launcher_ui.cjs`) to verify gamepad navigation and WebRTC room sync.
