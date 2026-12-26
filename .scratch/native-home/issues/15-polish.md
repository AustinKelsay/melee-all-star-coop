# Make local play easier to control and revisit

Status: resolved
Blocked by: 14

## Player outcome
Change settings, pause a local fight, explore past Runs and recover from a lost pad or room without closing the game.

## Acceptance checks
Verify both seats in a local fight, Apply and Back through the game menus, recorded seeds and Practice, private host/guest return, and legible motion at game resolution.

## Comments
- Baseline 49830de. Packages and desktop captures saved under .local/continuous/polish15.
- Failing checks exposed absent live settings, a missing history action and a generic closed-room response. The Linux worker now publishes audio and display state separately. The first fullscreen check saved On while leaving the child at 800 pixels. Preparing the outer SDL window at desktop size before switching and restoring its windowed bounds fixed both directions.
- A game capture showed the stock pause graphic over a running fight. Arena had overwritten the Direct pause bit. Enabling VS pause after Arena applies local rules fixed that. The first same-seed restart then stalled on the old opponent plan because a no-contest keeps the game number. Both local seats now retire the plan when returning from a confirmed exit.
- make engine-rooms && make build/last-heart-home passed. Build 0408a3b7000298b9a13353cb. make -j3 test test-classic-room test-pads test-desktop-pads passed, including a new SDL virtual pad detach and reconnect test. A final make test passed 347 Python tests plus campaign and rehearsal checks, including fresh score identities for restarts and no single-fight action on branching paths.
- Ran tests/home_window.py under isolated Xvfb with COOP_GAME_MENU=1 and each of COOP_TEST_PAUSE=1, COOP_TEST_LIBRARY=1, COOP_TEST_HISTORY=1 and COOP_TEST_CONTINUOUS=1. Logs in .local/continuous/p15-pass-*. Solo paused, reviewed the Run, changed volume, resumed, restarted at the same seed, reached combat again and quit in one game window with zero reported desyncs. The Couch test resumed with P2 after P1 paused. Verified the 800 to 1152 to 800 width round trip, cue toggle with volume still 40, Run Code and preset, and a two-fighter v12 record into Practice fight 3 of 7 at seed 17. Inspected compact and wide menu, pause, settings, retry and recorded stats captures.
- COOP_GAME_MENU=1 tests/home_online.py with two isolated Xvfb clients and private loopback signaling passed an incorrect code, retry, one-character edit, lobby, guest Back, second launch and combat through frame 180. Failed rooms retain only local choices and a public error category. Used codes require a fresh room.
- make native-portable && make native-preflight && make native-kit && tools/native/check-kit.sh passed and verified the matching Windows guest package. The new menu and pause controls target Linux quick play. Single-fight practice follows the existing All-Star and Doubles rule. No real remote player, physical controller, speaker test, native Windows desktop or complete campaign playthrough.
- COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_OBJECTS=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native passed with the Windows guest under Wine and the Linux host. Simulated regional conditions, 325 rollbacks including 62 in Sanctuary, deepest 7 frames. The isolated audio environment reported no default ALSA device.
