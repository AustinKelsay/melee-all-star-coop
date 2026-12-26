# Finish the in-game world and menus

Status: resolved
Blocked by: 10

## Player outcome
Play in the earned sky, smash targets, inspect shop goods, see the team react to defeat and set up a Run with the pad.

## Acceptance checks
Preserve confirmed credit and touch controls. Verify settings, codes, team and upgrade guides. Rebuild both platforms and check the compact view.

## Comments
- Saved e26faad and the 40d5afba7d31346e7d1b8437 builds and captures under .local/world/base.
- Added the v3 private game hooks, stage lighting and sky effects, five target objects, swept fighter hitboxes, shop meshes, moving defeat scenes and the in-game Run Library. The local launcher still owns preferences, Run Code validation and launching the selected seats. The Windows guest still enters through its launcher. Stock rendering is available with COOP_STAGE_OBJECTS=0.
- Tests for attacks, shop pages, menu navigation and library actions first failed against the previous implementation. The True Solo import test then caught a Couch setting surviving a Solo code. Corrected it and the zero-based index for sky effects. Initial failing output is in .local/world.
- With separate LAST_HEART_RECORDS_ROOT folders and COOP_CAPTURE=1, SANCTUARY=walk COOP_TEST_LOSE=1 python3 tools/arena_window.py encore passed. Inspected both animated fighters on Continue, the recap and the retry of fight seven. The local result assets had 60 and 50 animation ticks.
- COOP_TEST_JOURNEY=roguelike COOP_TEST_LAST_SHOP=1 python3 tools/arena_window.py boss-easy passed seven assisted fights and six rooms. Inspected compact shop rows, two separate picks, a locked vote, the upgrade guide and the map. The last shop spent five of seven coins on the Spare Heart. An early capture was still showing the shop, later captures showed the guide. The new Run reset progress.
- COOP_GAME_MENU=1 COOP_TEST_LIBRARY=1 make test-home-window passed on an isolated X display. Changed volume, shared, pasted and decoded a Run Code, then loaded the Boss Rush preset. Fighter select showed seven fights, Normal and 1 vs 1. Favorites, confirmation, malformed codes and scrolling rule edits were checked offline.
- make build/last-heart-home, make engine-rooms, make native-portable, make native-preflight, make native-kit and tools/native/check-kit.sh passed. Matching build 8a37e37728c850c6f125215e. Windows ZIP SHA-256 5ab0812f5dcf300c80f8d82fb38193ee31dd50519045a5fa2a583ba22c63f6db.
- COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_OBJECTS=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native passed. Local Linux host and packaged Windows guest under Wine, regional simulation, 51,786 packets, 244 drops, median pings 80 to 82 ms. 322 rollbacks, including 61 in Sanctuary, up to seven frames. This checked split votes, healing, undo and departure. No physical Windows PC, physical controller, remote players or speaker output checked.
- The initial strike fixture put a target in the path of the attacking body. Touch broke that one before the hitbox reached a second. Switched the rehearsal to the ordinary first course. The real smash broke the high target, but the scripted pickup missed while Fox was out of range. Stopped those runs and added a return smash and recovery before checking the Heart. Tests used private virtual practice, forced Aurora and an early course with no career credit.
- COOP_TEST_STRIKE=1 COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_STATS=1 SANCTUARY=walk LAST_HEART_RECORDS_ROOT="$PWD/.local/world/smashes" python3 tools/arena_window.py practice passed. Attack mask 4 at frame 64, one target broken, mirrored smash returned Fox to the station. Checked Aurora, the remaining targets and Team Stats at both sizes. Proposal, undo, agreement and exit reached fight two with three Hearts. The offline suite covers all five targets and the single reward, resimulated misses and touch. Did not play through every unlock or a full five-target sweep live.
- make -j3 test test-classic-room test-pads test-desktop-pads passed, including C++ results, guide input and Target Rush, 340 Python tests and virtual controllers. The Linux archive is source only. The two player test used local processes. No public matchmaking, upload or push.
