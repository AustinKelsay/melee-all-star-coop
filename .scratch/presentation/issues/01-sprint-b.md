# Follow the team from selection through the Sanctuary

Status: resolved
Blocked by: none

## Acceptance checks

Use the same cobalt, chrome and gold treatment and distinct port colors throughout the Run. Preserve the three Skies. Cover navigation immediately, flash only on a confirmed departure and leave native play unobstructed. Show shared supply, pedestals, the next encounter, route progress and Target Rush on Stage 85. Verify hidden encounters cannot affect the map or rail at any reveal distance.

## Comments

Offline draw and regression checks requested for Sprint B. Leave full builds and physical playtesting for after visual review.

2026-12-14 — The renderer reads a count of successful departures from the game thread. Failed votes never increment it. No animation waits for input or controls when the game advances. The three campaigns use the existing reveal window and public finale marker.

- `make test` passed, including 736 headless ImGui frames at 960×720, 1280×720, 896×504 and 1152×648. The HUD suite runs when the pinned Arena ImGui checkout is present. Changing unrevealed teams, stages, themes and twists left label text and vertex counts unchanged. The system Python suite ran 211 tests with five skips.
- `make test-pads` and `make test-desktop-pads` passed with virtual controllers. `make test-classic-room` passed all 41 cases with simulated local peers, including duplicate reports, splits, a disputed departure and a disconnect.
- `PYTHONPATH=tools .local/remote-env/bin/python -m unittest discover -s tests` passed all 211 tests with no skips.
- The C++17 Linux host `g++ -fsyntax-only` check passed for `tools/arena/draw.cpp`, `tools/arena/play.cpp` and `tools/arena/probe.cpp`. `python3 tools/next.py` and `git diff --check` passed.
- Inspected the four-panel offscreen render in `.local/sprint-b-preview.png`. Results and Stage 85 use neutral backgrounds under the real overlays. Native scene timing, live camera alignment, physical controllers and remote play remain unverified. No full native build was run.
