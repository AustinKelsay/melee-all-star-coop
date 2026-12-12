# Pick a Heart without accidentally switching recipients

Status: resolved

Blocked by: none

## Acceptance checks

Check the ground and a jump through the Heart, repeated A, passing by, undo, empty supply, and agreement in co-op. Show a pickup and immediate damage feedback in the room. Verify one confirmed spend and the actual next fight. Keep normal fights unchanged.

## Comments

Part of the Classic controller milestone in the [game brief](../../../docs/game-brief.md).

- In the owner's Solo replay the tree press at x = −61 started a jab. Another A press at x = −16, y = 23 passed through a Heart. The next grounded tap changed the heal to P2. A new Portal test failed at that airborne position. The replay check also rejected an earlier Solo recording with an attack during selection.
- A now works from the floor through the floating Heart. A held pickup or undo travels in the room's recorded controller data without issuing the normal move. The first implementation let a held undo start a special three frames later in a couch rehearsal. The revised input stays captured until released. Regression checks cover going past, jumping, holding, undoing, changing positions, a teammate joining, and a fresh visit. Fight controls have no remap.
- Pickups use a room prompt, a burst, the existing chime and a percentage countdown. The next fight preview and remaining inventory update immediately. The regular in-engine fighter percentage stays unchanged in Rest. The portal commits the heal once. Ticket 71 covers investigating a true engine item. No changes to damage rules, the one-Heart limit or the need for agreement.
- Saved the previous build as .local/fallback-80e48591 and dist/Last-Heart-Windows-80e48591.zip. Linux preflight passed there. Rebuilt with `tools/arena/build.sh` and `UV_OFFLINE=1 make native-portable`. ZIP validation and `UV_OFFLINE=1 make native-preflight` matched 1338638cc903c9c63630a031. `make -j3 test test-classic-room test-pads test-classic-presets` passed including 82 Python tests and 7,776 presets.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk COOP_TEST_AIR_PICKUP=1 python3 tools/arena_window.py practice` passed (.local/arena/play.IJJWxN). Couch P1 picked mid-jump, action 25 at y = 16. Undo remained idle. After agreement, the next fight began at 0% and 8% with three Hearts. The opener used assisted Practice.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` passed (.local/arena/native.u4yb1mp8). A split kept four Hearts. On the second visit both games agreed after undo and a new proposal. Four scenes, 236 simulated drops, 329 rollbacks including 60 in Rest, no reported desyncs. Isolated Wine and software rendering with keyboard inputs. No physical controllers or remote people tested on this build.
- `COOP_CAPTURE=1 COOP_TEST_STATS=1 SANCTUARY=walk COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 python3 tools/arena_window.py setup` passed the replay checks (.local/arena/play.DKJ96Q). Checked both aspect ratios. P1 went from 100% to 0%, P2 kept 62%, two Hearts remained. The original timed walk stopped just before the portal on a busy virtual display. An extra right input finished the walk. Changed the test to release right on a confirmed exit with a timeout.
- Repeated the same Solo setup command with the revised walk (.local/arena/play.Tv3ktd). Passed unassisted by the operator. The replay showed pick, undo and pick again, then fight 2 at 0% and 82% with three of four Hearts left.
