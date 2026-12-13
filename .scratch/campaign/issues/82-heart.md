# Make the Sanctuary pickup feel connected to the fighter

Status: resolved
Blocked by: 71, 73

## Acceptance checks

The field shows the recipient and local input at each available Heart. On agreement the Heart travels to that fighter, even for the Solo CPU. A held crouch must not undo an explicit pickup or repeat a cancelled heal. Keep the optional crouch gesture, movement, undo, HUD countdown and single confirmed portal cost. Check both aspect ratios, Solo, couch and the packaged guest.

## Comments

Recent Solo replay data showed the two fighters start together. The old field duplicated percentages and put PICK UP in a second box. It removed both Hearts at once on agreement and sent the effect directly to the digits. The controller playtest included three saves with no A press recorded.

- The original Portal test failed when A was pressed eight frames into a held crouch. The same crouch selected the Heart a second time and undid the pickup. An explicit A or B now consumes that crouch. Standing and crouching again still works.
- A single field label names the recipient. Buttons appear for the local players who can pick up or agree. Both keys appear when the two couch fighters overlap. The room tracks the two fighter positions for presentation, including the CPU. After agreement the Heart arcs to its recipient, then sparks follow the game's native damage digits. Rest uses the campaign effect with the existing chime. No game assets, pickup physics, reward rules, additional confirmations or changes to normal combat.
- Saved the prior working pair as `.local/fallback-e46f1e5` and `dist/Last-Heart-Windows-e46f1e5.zip`. Fallback preflight, ZIP integrity and version agreement passed. Rebuilt with `tools/arena/build.sh` and `UV_OFFLINE=1 make native-portable`. The new ZIP and Linux preflight matched 1df7b8fe9c1cf807bac7c7f1.
- `make -j3 test test-pads test-classic-room test-classic-presets` passed with 88 Python tests and 7,776 presets. Repeated the paired room test with an additional check that a moving recipient's position updates during P2 healing.
- `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk COOP_TEST_AIR_PICKUP=1 COOP_TEST_HEAL_UNDO=1 python3 tools/arena_window.py practice` passed on Linux (play.oGoj1D). The assisted opener led to a manual jumping proposal. Both players agreed, P1 undid and accepted again, and fight two began at 0% and 8% with three Hearts. Inspected 4:3 and widescreen prompts.
- `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 COOP_TEST_STATS=1 SANCTUARY=walk COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 COOP_TEST_CROUCH_PICKUP=1 python3 tools/arena_window.py setup` reached fight two (play.yYr5GQ). The driver was interrupted in the second fight. Identified the isolated window by test directory, display and process, sent its normal close event, and ran `arena_window.verify_portal` directly on the finalized recordings. Both seats passed. P1 picked five frames into crouch at frame 162, remained crouched for 81 frames including pickup, undid at 681, then used a fresh crouch. Fight two opened at 0% and 62% with two Hearts. Reviewed the pickup and the 4:3 and widescreen layouts.
- `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` used a fresh kit directory (native.j5j_m89p). The wrapper ended with status 143. The inner test logged PASS and all four paired recordings and network statistics were present. Independently reran portal, replay, confirmation and simulated network checks. Split kept four Hearts. Agree, undo and agree again left three, starting fight two at 0% and 8%. 246 simulated drops, 324 rollbacks including 58 at Rest, deepest seven frames, no reported desync.
- Isolated displays and scripted inputs only. P2 target tracking is covered by simulated game frames. The Solo capture healed P1. No live controller, audible playback, physical Windows machine or remote friend test.
