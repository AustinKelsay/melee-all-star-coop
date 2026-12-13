# Make the three campaigns easy to select in the desktop launcher

Status: resolved
Blocked by: 88

## Acceptance checks

Select Classic, Adventure or Roguelike for Solo and couch play with a pad, keyboard or mouse. Preserve the Classic shortcut and controls, roster toggle, route presets, independent fullscreen, controller indicators and Rehearsal. Keep the current initial selection and never launch a second game. Give each mode a short player-facing description.

## Implementation and checks

- Solo and Couch now show a campaign line with a description. Z on GameCube or keyboard, right shoulder on SDL gamepads, and a click on the line cycle campaigns. The default remains Classic. The original Classic route is labeled Shuffle to distinguish it from the campaign name. The original row, route, roster and fullscreen controls remain.
- Launcher dispatch clears inherited `MODE`, omits it for Classic and supplies `MODE=adventure` or `MODE=roguelike` for the other choices. Rehearsal and practice clear it too. No real game was launched.
- The new tests first failed for the missing campaign control and inherited mode. `g++ -std=c++17 -Wall -Wextra -Wpedantic -Itools/desktop tests/desktop.cpp -o /tmp/last-heart-menu-test-92 && /tmp/last-heart-menu-test-92` and `python3 -m unittest tests/test_desktop.py` passed. The tests cover cycling, held inputs, both seats, Classic defaults, rehearsal, practice, invalid mode and dispatch.
- Compiled a separate temporary menu binary and inspected Classic and Adventure at 1280×720 in disposable Xvfb sessions with `COOP_VIRTUAL=1`. A virtual X input check selected Adventure with Z, cycled to Roguelike by click and returned the expected Solo command with Enter. Text was legible without overlap in both captures. No physical adapter, gamepad, game or desktop session was used. Physical pad feel and the integrated game launch remain unverified.
- `make test-desktop-pads` passed in a private bubblewrap display for both the original Classic command and a GameCube Z press followed by SDL right shoulder, which selected Roguelike. Both runs verified that a held launch button is ignored, the launcher exits and the virtual controller is released.
- Built the actual menu with `make build/last-heart-menu`. `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 SANCTUARY=walk COOP_TEST_DESKTOP=1 COOP_TEST_MODE=adventure COOP_TEST_KEEP_RULES=1 python3 tools/arena_window.py reselect` passed. The unassisted Solo test used the launcher, First run, the game roster, changed partner, CPU, stage and difficulty, quit, picked a different fighter in a new room and reached combat again with the Adventure mode, seed 33811, Competitive stage and level 8 CPU. The second shortcut invocation during play launched no second game. Keyboard simulation only.
