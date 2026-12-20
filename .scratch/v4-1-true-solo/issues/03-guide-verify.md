# Spike 3 — True Solo guide and verification for v4.1.0

Status: resolved
Blocked by: 02

## Handoff for Neon

Work remains unstaged and uncommitted on `feat/v4-1-true-solo` at `50be86b`. The PDF is a generated, ignored file. Neither distribution ZIP was rebuilt. The live career and launcher preferences were left unchanged.

- Solo Run defaults to True Solo · Pure 1v1. Guide page 6 shows Rules → Match with Enemy Scaling and Pro partner controls. Pages 9–11 cover Sanctuary, the 21-upgrade solo pool and all nine synergies with goals enabled. Pages 12–13 follow Fox from a 1P Results card to the copied Career card.
- The seven launcher images came from the isolated run at `/tmp/last-heart-verify-lh410-spike3/proof/`. The two 1P HUD images use the current C++ renderer offscreen with fixture stats, no ISO artwork and a seeded finale. The normal PDF build uses existing local portrait overrides elsewhere.
- The updater tests treat 4.0.0 and 4.1.0 as up to date and offer 4.2.0. The revised current-version test failed on 4.0.0 before the bump and passed afterward.

## Verification on 2026-12-20

- `PATH="$PWD/.local/remote-env/bin:$PATH" make test` passed all native and rehearsal checks plus 326 Python tests with zero failures and zero skips.
- `make test-hud` passed 2,650 frames with no clipping or spacing assertion failures at 640×480, 960×720, 896×504, 1152×648, 1280×720 and 1920×1080.
- `make guide` produced 14 pages (4,165,570 bytes). `python3 tools/build_guide.py --check` resolved all 54 asset references. Checked print layout and image decoding in Chromium, fixed a page 6 footer collision, then inspected all 14 PDF pages rasterized with pdftoppm. No broken images, clipped content or overlapping panels. Raster previews and test logs are in `/tmp/lh410.NGSLgH56/`.
- Ran `.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py` with `--run-id lh410-03-verified` through `launch`, `doctor`, `drive --flow launcher-lobby`, `drive --flow career-records`, `drive --flow setup-and-packs` and `cleanup`, in order. Doctor confirmed isolation, matching HEAD and HTTP 200 for both APIs. All three summaries report zero console errors and zero viewport clipping at 1040×760 and 1280×800.
- Final proof remains in `/tmp/last-heart-verify-lh410-03-verified/proof/` with 161 files including 72 PNGs. Verified dimensions, artifact references, 0700 directories, 0600 files, no session credentials in proof and removal of the private data, launcher log and session. Launch clears `LAST_HEART_UPDATE_URL`.
- Verified default Pure 1v1, Classic Outnumbered, CPU, Pro and return to None (Solo) with preserved scaling. A trial showed stale help when Playwright changed an unfocused select. The harness now focuses it before selection. Both sizes check the visible controls, Pro level lock and return to scaling.
- The v13 Pure 1v1 clear and three v12 co-op clears earned all nine medals. Verified Solo (1v1), P1 Fox with 10 KOs, no P2 row or copied P2 text, an `LHRUN.4` code, exact clipboard/API parity for both cards and Load Seed. Unit tests cover the Outnumbered card. Setup checked the empty URL and a loopback 4.2.0 offer on 4.1.0 without installing.
- `bwrap --ro-bind / / -- python3 tools/records.py` returned 75 wins, 2 clears and 13 bonus Hearts. `python3 tools/next.py` and `git diff --check` passed. Verification used isolated fixtures and headless rendering. No live game, controller, Windows or remote session was run for this spike.

## Changed files

- `.agents/skills/verify-last-heart/SKILL.md`
- `.agents/skills/verify-last-heart/features/README.md`
- `.agents/skills/verify-last-heart/features/career-records.md`
- `.agents/skills/verify-last-heart/features/in-game-menus-and-hud.md`
- `.agents/skills/verify-last-heart/features/launcher-lobby.md`
- `.agents/skills/verify-last-heart/features/pro-ai-and-packs.md`
- `.agents/skills/verify-last-heart/features/updater-and-windows-kit.md`
- `.agents/skills/verify-last-heart/scripts/verify_harness.py`
- `.scratch/v4-1-true-solo/issues/03-guide-verify.md`
- `README.md`
- `dist/The_Last_Heart_Player_Guide.pdf`
- `docs/guide/guide.html`
- `docs/guide/img/launcher-card.png`
- `docs/guide/img/launcher-career.png`
- `docs/guide/img/launcher-code.png`
- `docs/guide/img/launcher-home.png`
- `docs/guide/img/launcher-lobby.png`
- `docs/guide/img/launcher-partner.png`
- `docs/guide/img/launcher-rules.png`
- `docs/guide/img/screen-roguelike.png`
- `docs/guide/img/screen-run-card.png`
- `docs/guide/pages.css`
- `docs/play.md`
- `docs/records.md`
- `tests/test_guide.py`
- `tests/test_launcher.py`
- `tests/test_updater.py`
- `tools/launcher/updater.py`
