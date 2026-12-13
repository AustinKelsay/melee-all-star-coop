# Show the real carryover percentage throughout Sanctuary

Status: resolved
Blocked by: 87

## Acceptance checks

Keep both displayed percentages aligned with confirmed carryover while saving, healing, undoing or visiting without Hearts. Preserve native movement, replay history and rollback. Exercise the issue on the confirmed path.

## Comments

An actual played room displayed P1 rising from 81 to 84, yet the portal carried 81. Verify the cause as far as the replay allows.

- The room replay also shows the fighter's damage rising from 81 to 84. The cause is not established. The portal retained 81 as the confirmed carryover.
- Record both planned HUD values on each confirmed room frame, including Save and empty supply. Continue using confirmed vote history for the heal animation and undo. The existing practice call reads the player fields and changes only its damage field; earlier checks found the fighter's replay damage unchanged by that call. This change does not alter the fighter inputs or campaign carryover.
- `make build/test-room-hearts && build/test-room-hearts` passed. Before the fix, the new Save assertion failed because the HUD history supplied no value. The test also covers healing, undo, older frames and empty supply. The two-seat room fixture was updated to expect carryover instead of no override.
- The owner’s replay showed the increases at the far left, exactly 60 frames apart. Reproduced with the new `COOP_TEST_ROOM_EDGE=1` scenario after an agreed heal in virtual couch Practice. Reviewed the camera-edge image and ran the updated portal verifier on play.BOfLAk. Fighter damage went from 5% to 10% off camera on both seats. Each incidental HUD update returned to 0% and the next fight opened at 0% and 8% with three Hearts. This checks the corrected value after the engine update, not subframe flicker. Repeat with `COOP_VIRTUAL=1 COOP_CAPTURE=1 SDL_VIDEODRIVER=x11 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_ROOM_EDGE=1 SANCTUARY=walk python3 tools/arena_window.py practice`.
- Passed `make -j3 test test-pads test-classic-room test-classic-presets` including both heal targets and zero Hearts. The matching pair af34dcb96b9c05bf60d263d4 passed `COOP_VIRTUAL=1 COOP_CAPTURE=1 SDL_VIDEODRIVER=x11 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 SANCTUARY=walk tools/native/wine.sh native` on the second attempt (native.qiod4oqw). The first attempt stopped during X window discovery. Confirmed two fights, accepted P1 heal, undo, reacceptance and carryover. Simulated 378 dropped packets and 1,000 rollbacks including 29 in the room, depth up to seven. Physical controller, speaker timing, Windows hardware and live networking were not tested.
