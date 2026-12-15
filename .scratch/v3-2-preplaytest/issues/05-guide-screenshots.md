# Fresh v3.2 Guide Screenshots and Player Guide PDF Refresh

Status: ready-for-agent
Blocked by: 04

## Acceptance checks

1. Capture fresh v3.2 screenshots (clean non-ISO overlays + updated GUI launcher screens in `docs/guide/img/`, and local ISO-rendered portraits/icons strictly in gitignored `.local/guide-shots/`) highlighting Roguelike 2.0 combat builds, Blitz/Hyper/Chaos, Trophy Room Clear Wall + MVP Awards, and Launcher Run Codes / Daily Challenge / Pad Tester.
2. Update `docs/guide/guide.html` (Version 3.2) and rebuild `dist/The_Last_Heart_Player_Guide.pdf` via `tools/build_guide.py --previews .local/guide-previews`.
3. `python3 tools/build_guide.py --check`, `tests/test_guide.py`, zero ISO artwork in `git status`, and visual QA of all updated PDF pages confirm zero overlap or clipping.

## Comments
