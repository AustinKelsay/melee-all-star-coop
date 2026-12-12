# Explain each Heart in the playable Sanctuary and recap

Status: resolved

Blocked by: 14, 34

## Acceptance checks

Keep the confirmed goal, outcome and reason readable in the walkable room, including a split vote, in both aspect ratios. Preserve the reason alongside the original goal in the final recap. Verify player identity for both Teamwork damage rules, goal-free rows, a missed KO, and the wipe/continue case. Cover Solo and two seats. No balance, handshake or reward changes.

## Comments

- Added failing checks for losing the settled reason after Rest and ambiguous damage attribution. A review row now owns the result. The live Sanctuary, optional ballot and recap refer to that one result. Both players see the deciding player's name or a tie. No new offer appears on a split vote and a wipe has no settled reason.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed, including 57 Python tests and 3,888 invitation combinations. Rebuilt the host and portable kit. `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed on 63d74c4e4de162513f16ac1a. A comparison of 144 seeded route outputs showed no change.
- `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 SANCTUARY=walk python3 tools/arena_window.py setup` passed on an isolated Solo display with keyboard input. Inspected P1 KO, Fast Friends missed and the intact Heart balance in both 16:9 and 4:3. P1 returned at 100% then healed to zero. The level 8 CPU kept 52%.
- `COOP_CAPTURE=1 SANCTUARY=walk COOP_TEST_CLASSIC=1 COOP_TEST_TEAMWORK=1 COOP_TEST_WALK_SPLIT=1 tools/native/wine.sh native` passed. Fast Friends showed 7s / 60s from 364 frames on both clients. A split retained four Hearts, the heal left three, and the next fight started at 0% / 8%. Linux and the Windows ZIP under Wine on isolated loopback saw 226 simulated drops and 323 rollbacks, including 60 in Rest. No real Internet peer or physical controller.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_TEAMWORK=1 python3 tools/arena_window.py practice` passed on two local Practice clients with the optional ballot, a split, heal, loss and continue. Inspected the recap on the loss screen. The time and earned goal remained on fight 1 while fight 2 was lost. Stills are in ignored dist/Playable-Sanctuary/Teamwork.
