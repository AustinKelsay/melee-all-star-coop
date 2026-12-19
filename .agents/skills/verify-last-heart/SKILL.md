---
name: verify-last-heart
description: "Verify The Last Heart (Melee All-Star Co-op) end to end: launch an isolated GUI launcher instance, drive real UI flows via Playwright/Chromium, verify career records, Pro AI packs, updater/Windows kit, and headless C++ menu/HUD renders."
---

# Verify The Last Heart

Use this skill to verify user-facing behavior of **The Last Heart** across its primary surface (the local web GUI launcher in `tools/launcher/`) and its companion surfaces (career records CLI `tools/records.py`, Pro AI pack validator `tools/native/pro_ai.py`, headless C++ menu/HUD renderer `build/test-hud`, and offline campaign engine `build/rehearse`).

Read [`features/README.md`](features/README.md) before driving a feature.

## Launch

Always launch an isolated verification instance with a disposable `--data-dir` (so the user's real `.local/records/classic.sqlite` and `.local/launcher-prefs.json` are never touched) and an ephemeral loopback port (`--port 0`, `--no-browser`):

```bash
.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py launch \
  --run-id "$RUN_ID"
```

- Starts `PYTHONPATH=tools .local/remote-env/bin/python -m launcher --port 0 --no-browser --data-dir /tmp/last-heart-verify-$RUN_ID/data` as a tracked child process.
- Waits until stdout prints `The Last Heart Launcher running at http://127.0.0.1:<port>/?token=<token>` **and** `GET /api/state` returns HTTP 200 with a valid `config` and `env` payload.
- Writes session metadata (`pid`, `url`, `entry_url`, `token`, `data_dir`, `proof_dir`) to `/tmp/last-heart-verify-$RUN_ID/session.json`.
- Proof artifacts go to `/tmp/last-heart-verify-$RUN_ID/proof/` (which survives `cleanup`).

## Doctor

Run this read-only check before driving or whenever behavior looks unexpected:

```bash
.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py doctor \
  --run-id "$RUN_ID"
```

Doctor verifies:
1. The recorded PID is alive and is our launched `python -m launcher` process.
2. `GET /api/state` with the session token returns HTTP 200 and reports the current git `HEAD` / native build status.
3. `GET /api/records` returns HTTP 200 against the isolated `data_dir` (not the repo's `.local/`).
4. `build/test-hud` and `build/rehearse` are built (or warns if `make test` has not been built yet).

Refuse to drive any launcher instance that was not started by `verify_harness.py launch`.

## Drive

Drive the launcher UI through real headless Chromium (via Playwright in `.local/remote-env/bin/python`) using accessible roles/names and stable control IDs:

```bash
.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py drive \
  --run-id "$RUN_ID" \
  --flow launcher-lobby
```

Built-in flows in `verify_harness.py`:
- `launcher-lobby` — opens `entry_url`, verifies Home (4 play choices + Career/Setup), enters Solo Run lobby, cycles Mode/Length/Difficulty, opens Rules (`Battles`/`Twists`/`Match` tabs + live help descriptions), opens Extras (Run Code copy/apply, presets), captures before/after screenshots + DOM/state JSON.
- `career-records` — seeds confirmed run records into the isolated `data_dir`, opens Career modal, visits Overview, Clear Wall and Skies & History, loads a recent seed, checks winning builds and sky persistence, and cross-checks against `GET /api/records` and `tools/records.py` CLI output.
- `setup-and-packs` — opens Setup modal, checks Game & AI, Online & Audio and Updates & Tools. Verifies the empty release URL and a loopback release offer without installing.

For non-browser surfaces, run the repo's real binaries directly:
- Headless C++ menus/HUD across 6 resolutions: `make test-hud` (or `./build/test-hud`)
- Full C++ + Python verification suite: `make test`
- Pro AI verification: `make pro-ai-check`
- Windows guest kit verification: `make native-kit`

## Evidence

Every verification run writes durable artifacts into `/tmp/last-heart-verify-$RUN_ID/proof/`:
- `*.png` — full-viewport screenshots (1280×800 and 1040×760) with visible app identity (`The Last Heart`) and active focus/descriptions.
- `*.state.json` — server `/api/state` and `/api/records` snapshots captured before and after user actions.
- `*.aria.json` — visible heading, button, alert, status, and description text captured from the live DOM.
- `summary-<flow>.json` — flow name, artifact list, console errors, clipping checks and git `HEAD` SHA.

Proof standards:
- Drive real UI buttons/inputs or real CLI commands—never mutate internal state directly to fake an outcome.
- Capture both the action and resulting state (including persisted prefs or SQLite DB read-back on mutations).
- Claim verification only from runs executed on the current `HEAD`.

## Cleanup

Always tear down after both passing and failing runs:

```bash
.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py cleanup \
  --run-id "$RUN_ID"
```

- Sends `POST /api/shutdown` first, then `SIGTERM` (and `SIGKILL` fallback) **only** to the recorded PID in `session.json`—never `pkill` by process name.
- Removes `data/` and `session.json` while **preserving** `/tmp/last-heart-verify-$RUN_ID/proof/`.

## Helpers

- [`scripts/verify_harness.py`](scripts/verify_harness.py) — executable harness (`launch`, `doctor`, `drive`, `cleanup`). Invoke with `.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py <subcommand> --run-id <id>`.
