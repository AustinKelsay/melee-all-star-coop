# Select a fighter with familiar controller gestures

Status: resolved

Blocked by: 71

## Acceptance checks

Test cursor travel, two distinct players, costumes, a CPU partner, Ready and B to change a pick. Use available local resources or original graphics. Confirm that each sound follows the visible action and both players enter as selected.

## Comments

Part of the Classic controller milestone in the [game brief](../../../docs/game-brief.md).

- Implemented the 26-name grid for manual Classic and single fights. The stick and D-pad move the marker. A places it, B lifts it, and A again readies. Start readies immediately. Ready is final in a private room. Local players can change a pick while waiting. Scripted Practice and the two-fight rehearsal keep their original confirmation.
- The first behavior checks for placement, team choice and feedback failed before implementation. `make -j3 test test-pads test-classic-room test-classic-presets` now passes, including the virtual adapter, paired menu, 82 Python tests and 7,776 presets. Checked vertical wrap, two cursors, CPU partner settings, held presses, cancel, Start, disconnect, invalid colors and cues on visible changes.
- A first attempt at separate costumes failed in both Solo and couch recordings. The installed Teams loader assigns costumes by team. P1 now cycles red, blue and green with the horizontal C-stick or 1 / 2. Defaults are unchanged. P2 cannot override P1. The game assigns both outfits. Checked fighter, team and costume fields separately after an older test mistook a change from red for a lost pick.
- Preserved c710e13 in .local/fallback-c710e13 and dist/Last-Heart-Windows-c710e13.zip. `tools/arena/build.sh`, `UV_OFFLINE=1 make native-portable` and `UV_OFFLINE=1 make native-preflight` passed for d3e6abee7de6cd9d369a7813. Use a matching host and guest for the updated selection messages.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_SELECT=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py play` passed (.local/arena/play.CqnzMC). Two local players changed selections, checked the route and moved independently. Both replays showed the selected green team against blue. Checked 4:3 and widescreen. Local examples are in dist/Character-Select.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_SELECT=1 tools/native/wine.sh native-live` passed (.local/arena/native.a2g_sisv). The extracted guest and Linux host agreed on both outfits and teams. Simulated 173 packet drops, 26 rollbacks to depth 7 and no reported desyncs.
- `COOP_CAPTURE=1 python3 tools/arena_window.py audio` passed (.local/arena/play.xboRMU). The idle Solo menu had music, silent underlying game effects and audible data in the fight effects channel after Ready.
- `COOP_CAPTURE=1 COOP_TEST_SELECT=1 python3 tools/arena_window.py solo` passed (.local/arena/play.7lfjxY). An earlier attempt timed out after 180 seconds while the fight was still running. Extended the result wait to 360 seconds for the Solo check. The rerun recorded 4,585 frames, both blue outfits against red, an active CPU teammate and the same selection on Continue. Rechecked the final replay verifier on the Solo, couch and Wine recordings.
- `COOP_CAPTURE=1 COOP_TEST_SELECT=1 python3 tools/arena_window.py reselect` passed (.local/arena/play.NUnqup and play.trhAbZ). Quitting left no career record. A fresh roster accepted a different choice and started the new fight with default colors.
- `COOP_CAPTURE=1 python3 tools/arena_window.py fight-couch` passed (.local/arena/play.t53AuG). Entered fight 10 from settings. The retry waited for P2, repeated the matchup and awarded no career credit.
- Window tests used disposable profiles, isolated displays and scripted keyboard events on normal gameplay paths. Controller tests used simulated pads. Physical controller feel, listening through speakers, a Windows PC and two remote players still need hands-on verification. The grid uses original text tiles without portraits.
