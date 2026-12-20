# Spike 3 — v4.0.0 guide, launcher version and verification

Status: resolved
Blocked by: none

Work is uncommitted on `feat/v4-0-release` at `8869675` for Neon’s audit.

## Player-facing changes

- The updater treats v4.0.0 and 3.9.1 as current or older and offers 4.1.0.
- The guide distinguishes five lobby modes from four Career campaigns. Pages 4 and 6 show Boss Rush. Pages 10–11 cover 24 Run upgrades, Cursed Altars, Relic Forge and nine synergies. Pages 12–13 follow Fox and Falco from Results to Career and a copied Run Card.
- Launcher images come from the disposable Chromium session. The two new HUD captures use the current C++ renderer with fixture stats and no ISO art. The Results image moved to `screen-run-card.png` so the old local `screen-results.png` override cannot replace it. The ignored PDF uses the normal local portrait overrides for remaining supported screenshots.

## Verification on 2026-12-20

- `PATH="$PWD/.local/remote-env/bin:$PATH" make test` passed native checks and 319 Python tests with zero failures and zero skips. `make test-hud` passed 2,452 overlay frames across six resolutions with no clipping or spacing assertion failures.
- `make guide` produced a 14-page PDF (3.96 MB). `python3 tools/build_guide.py --check` resolved all 54 asset references. Inspected all 14 rasterized pages, checked image decoding and print layout in Chromium and verified the PDF text and page count. No missing images, page overflow or overlapping content panels.
- Ran `.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py` with `--run-id v400-03-final` in order through `launch`, `doctor`, `drive --flow launcher-lobby`, `drive --flow career-records`, `drive --flow setup-and-packs` and `cleanup`. Doctor confirmed isolation, matching HEAD and HTTP 200 for state and records. All three summaries show zero console errors and zero viewport clipping at 1040×760 and 1280×800.
- Boss Rush opened with seven fights, Captains, Boss Duo and All Eligible. The v12 fixture earned all nine medals including Boss Slayer, four clears and all three finales. Both window sizes passed Team Stats, Blood Oath with Crimson Pact, View Run Card from Overview, and exact clipboard comparison against the API. History scrolls vertically within its drawer. Setup checked an empty URL and a loopback v4.1.0 offer without installing.
- Proof remains at `/tmp/last-heart-verify-v400-03-final/proof/` with 127 artifacts including 58 PNGs. Checked file permissions (0600), directory permissions (0700), redacted output and cleanup of the isolated data and session. Launch clears `LAST_HEART_UPDATE_URL`.
- `bwrap --ro-bind / / -- python3 tools/records.py` reported 75 wins, 2 clears and 13 bonus Hearts. `python3 tools/next.py` and `git diff --check` passed. No writes to live records or launcher preferences. Neither distribution ZIP was rebuilt. Verification used offline fixtures and headless rendering. No physical controller, Windows or remote multiplayer session was run.

## Changed files

- `.agents/skills/verify-last-heart/SKILL.md`
- `.agents/skills/verify-last-heart/features/README.md`
- `.agents/skills/verify-last-heart/features/career-records.md`
- `.agents/skills/verify-last-heart/features/in-game-menus-and-hud.md`
- `.agents/skills/verify-last-heart/features/launcher-lobby.md`
- `.agents/skills/verify-last-heart/features/pro-ai-and-packs.md`
- `.agents/skills/verify-last-heart/features/updater-and-windows-kit.md`
- `.agents/skills/verify-last-heart/scripts/verify_harness.py`
- `.scratch/v4-0-release/issues/03-guide-verify.md`
- `README.md`
- `dist/The_Last_Heart_Player_Guide.pdf` (generated, ignored)
- `docs/guide/guide.html`
- `docs/guide/img/launcher-card.png`
- `docs/guide/img/launcher-career.png`
- `docs/guide/img/launcher-code.png`
- `docs/guide/img/launcher-home.png`
- `docs/guide/img/launcher-lobby.png`
- `docs/guide/img/launcher-rules.png`
- `docs/guide/img/screen-results.png` (removed, replaced by screen-run-card.png)
- `docs/guide/img/screen-roguelike.png`
- `docs/guide/img/screen-run-card.png`
- `docs/guide/pages.css`
- `docs/play.md`
- `docs/records.md`
- `tests/test_guide.py`
- `tests/test_launcher.py`
- `tests/test_updater.py`
- `tests/test_verify_harness.py`
- `tools/launcher/updater.py`
