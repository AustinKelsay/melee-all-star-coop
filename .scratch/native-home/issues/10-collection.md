# Browse the collection and campaign inside the game

Status: resolved
Blocked by: 09

## Player outcome
Visit Career, rotate a fighter trophy, practise an encounter, scout the route, vote on stage and see both winners celebrate in 3D.

## Acceptance checks
Check the menu with a controller layout, career data and practice isolation. Verify route visibility, stage votes and live geometry on the private build.

## Comments
- Saved d518a6f binaries, captures and matching build ed8533bf0267ada1f80723a7 in .local/deep/native-base before changes.
- Added Career, Trophy Room and Single Fight setup to Linux quick play. Controller controls share Home with the keyboard. Local records pass through a temporary display summary. Only the existing Run and records paths can award credit.
- Replaced the victory strip with animated 3D triangles on GX. The Trophy Room and route share that renderer. The Sanctuary stage draws the effects, with labels projected from the stage camera. Healing, undo, split votes and departure use the existing confirmation rules.
- First failing checks covered Home navigation, map handoff and the panel map at a fork. The gallery test initially expected trophies on entry and now checks Medals first. The first career fixture lacked a registered session. Corrected the fixture and verified that only a registered Run awards First Clear. Captures caught a camera crop, an edge-on paper fighter, overlapping Climbers and an exit warning covering P2. Adjusted the framing, poses and label locations.
- COOP_GAME_MENU=1 make test-home-window passed in a private Xvfb session. Checked advanced settings, roster, map, difficulty and the first fight. COOP_GAME_MENU=1 COOP_TEST_COLLECTION=1 make test-home-window selected fight 2 of 13 in Practice, started it with zero Hearts and reached frame 180 with no record. These checks ran before the last map and lighting adjustments.
- SANCTUARY=walk COOP_CAPTURE=1 COOP_TEST_CELEBRATION=1 LAST_HEART_RECORDS_ROOT="$PWD/.local/deep/finale" python3 tools/arena_window.py clear passed the assisted finale. The two live fighters used 6190 and 5164 triangles with 140 and 80 ticks. Checked animation, recap and a new Run at fight 1. This was an isolated finale rehearsal.
- make engine-rooms, make native-portable, make native-preflight, make native-kit and tools/native/check-kit.sh passed. Both builds identify as 40d5afba7d31346e7d1b8437. Windows ZIP SHA-256 a91675bf072778be6befe9ec0bc80802f7ec4db1c5b50e5544e609e270631d18. COOP_GAME_MENU=0 selects desktop quick play. COOP_STAGE_OBJECTS=0 selects the local stock renderer.
- COOP_GAME_MENU=1 COOP_TEST_WALL=1 make test-home-window passed. The final private build decoded each of the 26 local models, turned and zoomed the first and reloaded it after wrapping the list. Inspected captures, including the paper profile and both Climbers. The test now prints the specific path that passed.
- make -j3 test test-classic-room test-pads test-desktop-pads passed with the offline C++ tests, 335 Python cases, room and virtual pad checks. The first Python run failed on the unregistered test fixture noted above.
- Linux quick play owns the new entry pages. Windows keeps the guest launcher. The stock renderer and detailed team and upgrade guides are still available. The host evaluates mesh poses and lighting, and the game draws them. Local tests used disposable records. No physical pad, remote player, physical Windows machine or speaker output was verified.
- Rechecked the assisted finale on the final build with LAST_HEART_RECORDS_ROOT="$PWD/.local/deep/verified". PASS clear window. No career events appeared in the test log.
- COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_OBJECTS=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native passed on the final package. Linux and the Windows ZIP under Wine shared four scenes in a local regional simulation. 51,880 packets sent, 246 dropped, median pings 80–82 ms, 327 rollbacks including 60 in the Sanctuary, seven frames maximum. The split preserved four Hearts. After the heal, fight 2 began at 0% and 8% with three Hearts. Verified the revised labels in the captures.
- python3 tools/next.py, git diff --check and git diff --cached --check passed. Local commit and local archives only.
