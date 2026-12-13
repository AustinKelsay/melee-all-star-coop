# Polish the flow from a fight to Rest and back

Status: resolved

Blocked by: 77

## Acceptance checks

Review actual footage at both aspect ratios. Check control response, camera, audio, crowded overlays and pauses between matches. Test win, defeat, continue, quit and rematch. Keep fight controls and confirmed results intact.

## Comments

Part of the Classic controller milestone in the [game brief](../../../docs/game-brief.md).

Try the game's own fight introduction, results and continue screens first. Revisit the installed All-Star Rest scene and Heart behavior. Keep campaign progression and spending tied to confirmed results and joint votes.

## Changes and verification

- The installed v1.0.70 Slippi scene runs Melee’s Classic VS intro in major 08, minor 04. In the installed source, `mu_slippi_menu.c` sends Party mode to Results and disconnects it. This private room returns to character select. Its scene list has no shared Continue. Keep Classic’s retry, recap and continue controls. The room still uses the actual All-Star Rest stage (85), its camera and portal, with the shared [Heart preview and undo](71-items.md).
- Before the change, the loading map covered nearly the whole intro. The Sanctuary title covered the real Game! while portal exit showed a false Game! over the room (play.W9Yj4T). Preserve the game's combat ending through scene exit. Keep the portal covered, quiet the hidden setup and reveal the room at movement readiness. The brief matchup and carryover summaries run during existing loading time. No timers, extra confirmations, changes to fight inputs or new progression paths.
- The first prototype (play.btsQMu) exposed queued character select frames at intro entry and a stale portal frame on the second intro. Check the actual HUD frame on the rendering thread before revealing the splash. The controller tests first failed on missing scene handling, then on the missing presentation callback. They now cover stale frames, overlay, mute state, held buttons and returning control.
- Saved the previous pair in `.local/fallback-c7bdaa6` and `dist/Last-Heart-Windows-c7bdaa6.zip`. Built with `tools/arena/build.sh` and `UV_OFFLINE=1 make native-portable`. `UV_OFFLINE=1 make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed for 18570fb04a379924f041cf24.
- `make -j3 test test-pads test-classic-room test-classic-presets` passed (84 Python tests, 7,776 presets, simulated controllers and two-seat progression including mismatches and disconnects).
- Filmed the isolated `COOP_TEST_CLASSIC=1 SANCTUARY=walk python3 tools/arena_window.py practice` path with a private Xvfb recorder at 16:9 (play.47Hr0Y with COOP_TEST_HEAL_UNDO=1) and 4:3 (play.5whdFr). Both passed. Reviewed both VS sequences, Ready, Go, combat Game!, the room, moving camera, pickup and portal. Melee’s Go remains briefly visible as movement starts in Rest. The Heart markers follow the camera. The second fight started at 0% and 8% with three Hearts. No hidden roster or extra Game! appeared in the reviewed final transitions.
- `COOP_CAPTURE=1 python3 tools/arena_window.py encore` (play.HGkvaO) passed defeat, recap, both players confirming a continue, replay of the same finale and final defeat. `SELECT=doubles COOP_CAPTURE=1 python3 tools/arena_window.py reselect` (play.2qifBK, play.8p9t3k) passed Solo quit without credit, fresh fighter and new match.
- `SELECT=native COOP_CAPTURE=1 COOP_TEST_ROSTER_RULES=1 python3 tools/arena_window.py fight-couch` (play.8mTNdh) passed. The driver waits for interactive results after the report, replacing its one-second guess. P1 alone could not retry. Both attempts used fight 10, fighters 22 and 7, team 2 and costumes 3 and 0.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` (native.q6w8a5bz) passed with the extracted Windows guest. A split preserved four Hearts. Agreement, undo and re-acceptance spent one at exit. The simulated link dropped 252 packets and saw 324 rollbacks, 62 inside Rest, to depth seven with no reported desyncs.
- Final review found the new loading branch skipped the previous Heart sound reset. Added a failing test for stale votes and reset the cue during loading. Repeated the suite, both builds, preflight and ZIP verification above for `b30d794f625684bbc70059eb`. The previous Linux copy also passed preflight and its recovery ZIP passed CRC and version comparison.
- The final Wine repeat (native.qxanko2o) was interrupted after both clients confirmed the second portal, before fight two. Independently checked all three saved pairs with `arena_window.verify_pair`. Both clients showed 5% → 0% → 5% → 0%, then agreed on 0%, 8% and three Hearts. The guest recorded 146 rollbacks and both reported zero desyncs. The preceding build completed the full test including fight two.
- All checks used isolated virtual displays, scripted controls or simulated pads. Audio checks cover mute state and sound events. Physical controllers, audible playback, Windows hardware and remote play remain unverified.
