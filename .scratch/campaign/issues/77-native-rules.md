# Choose Classic settings from the game's rules flow

Status: resolved
Blocked by: 76

## Acceptance checks

Check which native rules controls can round-trip the Classic choices. Preserve the actual seed, partner, stages, items and challenges. Put Classic-only choices within reach of the controller. Keep the native roster visible on return and prevent held buttons from confirming.

## Implementation and checks

The installed v1.0.70 Doubles scene rejects the stock Rules button in `mu_friends4_host_only` and skips outbound `mu_f4_rules` and `mu_f4_rules_x` edits. The room fields for time, stocks, item mask and other versus settings cannot represent a Classic route, seed, partner progression, goals or finale. Direct has no Classic settings exchange either. Keep the installed glove and roster. Read the game’s per-port cursor report and use the bar above the portraits to open [Classic’s rules](../../../docs/play.md#rules-on-the-roster). This is a mod panel in the existing scene. The game library and game data are unchanged.

- Local P1 can point and press A or tap Y. A applies the draft, B discards it. Hold protection covers opening with the stick at the screen edge, holding A or B, and P2 input while editing. In a paired lobby either unready player can review the agreed invitation. Only local games edit rules after launch.
- `make -j3 test test-pads test-classic-room test-classic-presets` passed including 84 Python tests, 7,776 presets, independent couch input, guest port 4, both columns, seed preservation, held buttons and the previous grid path. The initial tests failed on missing cursor and review handling. An added stick test reproduced an unintended partner change before the neutral guard.
- `tools/arena/build.sh`, `UV_OFFLINE=1 make native-portable` and `UV_OFFLINE=1 make native-preflight` passed for `67c5ac92bbf3c75cf69b081b`. Saved the previous pair at `.local/fallback-bec539b` and `dist/Last-Heart-Windows-bec539b.zip`.
- The first 4:3 inspection (play.ThB1bA) showed the bar crossing the top row and the old text showing through. Fixed the scaling and opacity. Rechecked both widths in private Xvfb sessions.
- `SELECT=native COOP_TEST_CLASSIC=1 COOP_TEST_RULES=1 COOP_CAPTURE=1 COOP_TEST_ROSTER_RULES=1 tools/native/wine.sh native-live` (native.mx2f2p8s) passed. Both the Linux host and extracted Windows guest reviewed the rules after placing their coins. Tried editing and held confirm on both. The seeded Themed, Teamwork and Encore route with curated items and Progressive CPUs survived unchanged. Both recordings agreed on the team and costumes. The isolated link dropped 85 packets and rolled back 29 times up to seven frames. No reported desyncs.
- `SELECT=native COOP_TEST_ROSTER_RULES=1 COOP_CAPTURE=1 python3 tools/arena_window.py fight-couch` (play.LcmvJn) passed end to end. Opened with the glove, discarded an item change, reopened with Y and applied fight 10. Both attempts kept seed 33811, stage 31, level 7 opponents, items off and the same two fighters and costumes.
- `COOP_TEST_ROSTER_RULES=1 COOP_CAPTURE=1 python3 tools/arena_window.py game-select` (play.s8hFb0) passed. Solo Direct kept Vanilla CPUs after cancellation, applied partner 19 and repeated the Boss Duo on stage 32 with the same seed. Coin undo, team, menu audio events and retry checks passed.
- These were isolated virtual displays with scripted inputs. Wine exercised the packaged guest locally. Physical controllers, speaker timing, Windows hardware and remote play remain unverified.
