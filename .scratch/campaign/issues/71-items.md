# Investigate engine Heart pickups and real damage feedback

Status: resolved

Blocked by: 70

## Acceptance checks

Check whether the installed game supports an item pickup, sound, animation and damage change in Rest on both hosts. Demonstrate the same state after undo and rollback. Reject any approach that leaks into combat, duplicates a spend or requires bundling private assets. Record remaining limits.

## Comments

Part of the Classic controller milestone in the [game brief](../../../docs/game-brief.md).

- The installed v1.0.70 host exposes item snapshots for reading. The symbol map names internal Heart routines, but neither host has a supported operation to spawn, target, undo and synchronize a Heart with them. Keep the campaign pickup and effects. The game provides the actual damage digits. A physical item with the game's own pickup animation and item sound remains deferred.
- The previous couch recording (.local/arena/play.IJJWxN) failed the new HUD check. In a disposable Linux experiment (.local/arena/play.3tSHMs), reading a slot with MU_PRACTICE_GET_PLAYER and changing just its current damage through SET_PLAYER drove the game's HUD from 5% to 0% and back. The fighter stayed at 5% in the post-frame stream. The fixed-frame experiment was removed.
- The game thread now drives the HUD at the start of each Rest frame using the prior local frame or the paired replay's confirmed frame eight ticks back. A short history supplies the same value during rollback. Undo restores carryover. The actual heal and Heart cost stay at portal confirmation. Pickup glints lead to the fighter's digits. Undo uses the host's back sound. Re-entering the room silently resets the previous choice.
- Backed up 327dba7 to .local/fallback-327dba7 and dist/Last-Heart-Windows-327dba7.zip. Fallback preflight passed. Rebuilt with tools/arena/build.sh and UV_OFFLINE=1 make native-portable. ZIP validation and UV_OFFLINE=1 make native-preflight passed for acfb678d78e1991cd381d330. The release uses the installed game unmodified.
- `make -j3 test test-classic-room test-pads test-classic-presets` passed, including 82 Python tests and 7,776 Classic presets. Coverage includes both recipients, undo, expired history, re-entry, cue choice and the replay delay.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk COOP_TEST_AIR_PICKUP=1 python3 tools/arena_window.py practice` passed on the first Linux HUD build (.local/arena/play.pVe7uT). Both clients reported 5, 4, 3, 2, 1, 0 on P1 after agreement. P2 kept 8%. Three Hearts remained. The final animation and sound changes followed this check.
- The expanded `make test-classic-room` passed. Both simulated seats approached P2's Heart, previewed the heal and withdrew it before picking P1. The HUD override disappeared on exit, on empty supply and after a split. The mismatch and disconnect cases also stopped.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` passed (.local/arena/native._luko3tv). Extracted the final ZIP into an empty kit folder. Four scenes, 253 simulated drops and 316 rollbacks, including 55 in Rest to depth 7. No reported desyncs. Both clients displayed 5% → 0% → 5% → 0%, with P2 at 8%. Split left four Hearts, and the portal spent one after re-acceptance. Compared the in-game HUD callbacks with the Windows captures and both finalized replays. The replay's fighter damage stayed 5% and 8% in Rest. The next fight started at 0% and 8%.
- Final Linux Solo `COOP_CAPTURE=1 COOP_TEST_STATS=1 SANCTUARY=walk COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 python3 tools/arena_window.py setup` passed (.local/arena/play.Zl5Q9w). Normal opener with a CPU teammate. P1 showed 100% → 0% → 100% → 0%, P2 kept 111%. The next fight started at 0% and 111% with two Hearts. Checked 4:3 and widescreen captures.
- Final couch `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk COOP_TEST_AIR_PICKUP=1 COOP_TEST_HEAL_UNDO=1 python3 tools/arena_window.py practice` passed (.local/arena/play.DcM2Dl). Airborne pickup, cancel, agreement, undo and agreement again. Fight two began at 0% and 8% with three Hearts. The couch and Wine openers used assisted Practice. All gameplay tests used software rendering, isolated virtual displays and scripted inputs. Physical controls, audible playback and two real computers remain unverified.
