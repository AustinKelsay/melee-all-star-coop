# Fresh v3.2 Guide Screenshots and Player Guide PDF Refresh

Status: resolved
Blocked by: 04

## Acceptance checks

1. Capture fresh v3.2 screenshots (clean non-ISO overlays + updated GUI launcher screens in `docs/guide/img/`, and local ISO-rendered portraits/icons strictly in gitignored `.local/guide-shots/`) highlighting Roguelike 2.0 combat builds, Blitz/Hyper/Chaos, Trophy Room Clear Wall + MVP Awards, and Launcher Run Codes / Daily Challenge / Pad Tester.
2. Update `docs/guide/guide.html` (Version 3.2) and rebuild `dist/The_Last_Heart_Player_Guide.pdf` via `tools/build_guide.py --previews .local/guide-previews`.
3. `python3 tools/build_guide.py --check`, `tests/test_guide.py`, zero ISO artwork in `git status`, and visual QA of all updated PDF pages confirm zero overlap or clipping.

## Comments

- Captured fresh non-ISO v3.2 screenshots into `docs/guide/img/` (`launcher-lobby.png` showing Daily Challenge, LHRUN Run Codes, Classic Chaos, and 7 Pro AIs; `screen-roguelike.png` showing Roguelike 2.0 Sanctuary with 10 stacked Active Bonuses including Giant Brew, Juggernaut, and Last Stand ON; `screen-results.png` showing Team Victory + 4 gold MVP award badges; `screen-vs.png` showing Corneria + TEAM POWER badge).
- Updated `docs/guide/guide.html` to Version 3.2 (`f3a1d636b37f`), rebuilt `dist/The_Last_Heart_Player_Guide.pdf` (12 pages, 9.1 MB), passed `tools/build_guide.py --check` + `tests/test_guide.py`, and visually inspected rendered pages `p-01`, `p-06`, `p-10`, `p-11`, `p-12` (zero clipping or overlap; zero ISO artwork in git).
