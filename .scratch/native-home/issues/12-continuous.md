# Run local play in a continuous native process

Status: resolved
Blocked by: 11

## Player outcome
Move between home, fighter select, battle and the next setup without reopening the game.

## Acceptance checks
Verify a stable game PID and window through setup and return, both local seats, and confirmed fight results. Keep online and stock paths working.

## Comments
- Baseline ebc5b22, binaries, packages and captures saved under .local/continuous/base.
- First tests exposed competing fixed memory reservations and a startup fault reading the other seat's clock page. The second Linux game image now uses its own addresses. A delayed selection also exposed swallowed boot inputs. Switching to couch initially left one door, and an early attempt to lift a restored coin with Back closed the scene. The persistent roster now uses both native doors and returns a restored coin through the game's own door update.
- make engine-rooms passed. COOP_GAME_MENU=1 COOP_TEST_CONTINUOUS=1 ran tests/home_window.py on a private Xvfb display with a disposable profile (.local/continuous/team4). One game PID and one embedded window through Solo, Home, P2 pick and undo, Practice fight 2, defeat on both seats, Home, new Couch picks and fight 1 of a fresh Run. Both simulations used the same new seed. No practice score. Checksums agreed through frame 181 of the second fight. Inspected the captured rosters, result, return and combat.
- COOP_GAME_MENU=1 with COOP_TEST_PARTNER=1 and COOP_TEST_LIBRARY=1 passed on separate disposable displays. Checked the partner level and the Boss Rush roster after a Run Code round trip. The first library capture preceded the visible roster because the hidden seat reached frame 780 first. The test now waits for the visible roster too.
- make -j3 test test-classic-room test-pads test-desktop-pads passed in the project's Python environment, including 342 Python tests, C++ campaign checks and virtual controllers. System Python alone lacked aiortc. The new tests check rules, linked score files and virtual isolation.
- COOP_GAME_MENU=1 make test-home-online passed with two local desktops, a private signaling service, guest Back and a second Run. Online continues to use a dedicated client. The launcher and its settings and records services stay separate from the game process.
- make native-portable, make native-preflight, make native-kit and tools/native/check-kit.sh passed, build 5ed84d73acd26d6ceee9e068. COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_OBJECTS=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native passed with the Windows ZIP and Linux host on a simulated regional link. 317 rollbacks, 58 in Sanctuary, deepest 7 frames. No external peer, physical pad playthrough, speaker test, native Windows desktop or full campaign clear tested in this pass.
- COOP_GAME_MENU=0 COOP_STAGE_OBJECTS=0 make test-home-window passed on the stock path, including launch recovery, focus, resize, both rosters, re-entry, combat and close.
