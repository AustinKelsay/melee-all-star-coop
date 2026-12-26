# Keep a native session from boot through local and private play

Status: resolved
Blocked by: 13

## Player outcome
Start directly, switch to online and back without a fresh game client, and manage settings and records within the game.

## Acceptance checks
Exercise boot without scripted navigation, local fights, room host and guest, return and repeat, settings and career with isolated data. Verify compatibility and fallback behavior.

## Comments
- Baseline e03dacb. Archived local packages and desktop test logs under .local/continuous/native-base.
- Direct boot failed on the baseline at frame 84. Removing menu input exposed a dependency on scripted scene detection and a hidden Direct coin that kept the second seat out of the fight. The engine now samples the scene itself and mirrors the agreed fighters into the second roster. Both simulations reached scene 8 on frame 5 with neutral input.
- make engine-rooms and make build/last-heart-home passed. Checked reverse application of each installed patch. The final build is 755d60fd91960ffdeebf1a66. The existing desktop entry points to this checkout.
- COOP_GAME_MENU=1 COOP_TEST_CONTINUOUS=1 tests/home_window.py under private Xvfb passed Solo Back, compact Couch selection, P2 pick and undo, Practice defeat and a fresh couch fight in the same PID and window. The second fight matched through frame 180. Start to logged roster measured 0.33 seconds including the test key hold and release. One concurrent X server closed during the second fight. The independent display run passed (.local/continuous/pass-CONTINUOUS).
- COOP_GAME_MENU=1 tests/home_online.py with two isolated Xvfb desktops and local signaling exposed a restored host coin on the second Run. Clearing the native door while in Home fixed it. The final test kept each game's PID and child window for host, guest, guest Back, room return and a second launch through combat frame 180. Both sides reported matching checksums. COOP_TEST_LOCAL_RETURN=1 separately passed two room visits, leave and Solo combat in the original process.
- The new profile tests first failed without the engine profile module. make -j2 test test-classic-room test-pads test-desktop-pads passed including 344 Python tests, C++ and virtual controller checks. The profile tests cover settings round trip, keeping machine paths out, distinct native and guest scores, SQLite collection and Practice exclusion. Virtual games never register wins.
- COOP_GAME_MENU=1 COOP_TEST_LIBRARY=1 tests/home_window.py passed a volume change, Run Code round trip, preset and roster in the same game. Inspected menu, career, room, roster and fight captures including 800x600, 960x600 and 1152x648. Back-to-back Xvfb reuse failed once. A separate startup scan saw a disappearing temporary window. The harness skips just that X11 BadWindow and waits for the visible renderer.
- make native-portable, make native-preflight, make native-kit and tools/native/check-kit.sh passed. COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_OBJECTS=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native passed on the packaged Windows guest and dedicated Linux host under simulated regional conditions. 328 rollbacks including 60 in Sanctuary, maximum depth 7. No real remote peer, native Windows desktop, physical pad, speaker test or full campaign playthrough.
- COOP_GAME_MENU=1 COOP_TEST_PROFILE=1 tests/home_window.py passed after the harness fix. Visited all four Career tabs and verified the saved sky on a fresh isolated profile. The unlocked-sky progression test also passed with a synthetic completed Run.
