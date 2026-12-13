# Launch local Classic from the existing game shortcut

Status: resolved
Blocked by: 73

## Acceptance checks

Open Solo and couch Classic without a terminal. Use the established route and roster options. Keep the grid default, two-fight rehearsal and Practice. Check held inputs, cancel, duplicate activation, fresh launch after exit and adapter handoff. Exercise real game startup from the shortcut on isolated displays. Leave hardware and human playtesting on [74](74-feel.md).

## Comments

The installed desktop entry calls `tools/desktop/launch` with no settings. It only reaches the original two-fight room. Its sole extra action is scripted Practice. Keep the entry working without reinstalling it.

The shortcut now opens the [local menu](../../../docs/play.md#app-launcher). Solo and couch use the same make targets as terminal play. One desktop lock covers the menu, game and fresh room on quit. Independent terminal sessions stay outside the lock. The original grid and Classic rules remain the defaults.

- `make shortcut` with disposable XDG data passed desktop-file-validate. Both Exec lines matched the installed entry. Private display captures covered Solo, couch and Rehearsal, cancel, duplicate clicks and a fresh launch.
- `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_TEST_DESKTOP=1 COOP_CAPTURE=1 python3 tools/arena_window.py reselect` opened First run and the Melee roster, entered fight one, quit without credit and entered a new fight with another fighter and the original CPU. The second pick now starts from the top edge after a fixed hold overshot a portrait.
- The same command with `play` selected two fighters, rejected a duplicate launch, recorded 138 frames of opposite directions and verified both replays including team and costumes. Both modes logged seed 33811, fight 1/7, stage 28 and two Hearts.
- An early duplicate probe lacked the virtual flag. An extra menu may have reached the desktop and polled hardware. It was stopped before game launch. The probe now sets virtual input and X11 explicitly. Desktop tests with a missing virtual flag fail before device access.
- `make -j3 test test-pads test-desktop-pads test-classic-room test-classic-presets` passed 87 Python tests, 7,776 presets and checks for route dispatch, cancellation, locking, held A, simulated adapter port 4, virtual SDL input and device release before the launch decision. `PYTHONPATH=tools python3 -m native.check_portable` verified the unchanged ZIP against Linux version b30d794f625684bbc70059eb.
- These checks use local input simulation. Physical USB handoff, desktop audio, human play and two computers remain separate checks.
