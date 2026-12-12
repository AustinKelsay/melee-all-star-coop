# See the team before spending a continue

Status: resolved

Blocked by: 29, 30

## Acceptance checks

A team wipe currently shows the continue count and fight number but omits which duo, stage and bonus will return. Show these on the Continue screen. Keep the 0% reset, cost, Hearts and Solo or shared confirmation clear. Only advertise open bonus offers while there is a continue. Check the recorded Encore retry, both paired screens for a themed bonus, and no offer after exhaustion. Preserve result actions and recap.

## Comments

- Added the retrying rivals to Continue, including the named milestone or finale, extra stock, stage and CPU level. A pink line shows only the goal still available. Kept both damage reset and confirmation instructions on screen. No new button or rule.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed. Added a seed 1 Normal case that wipes on the themed bonus in two isolated seats. Both see the same pairing, stage, Quick Clear and level before they confirm. The rematch keeps them. Built both clients, ran preflight and verified the Windows ZIP at dd3870fa5aadf2e489f7be4c.
- `COOP_TEST_SCOUT=1 COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` passed. Two portal visits, first split with four Hearts intact, then a P1 heal into fight two at 0% and 8% with three Hearts. Matching replays with 236 simulated drops, 319 rollbacks including 60 in Rest.
- `COOP_TEST_SCOUT=1 COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_RULES=1 tools/native/wine.sh native-live` passed with 75 simulated drops and 22 rollbacks. Each seat moved independently. Inspected both result screens for Fast Friends, Dream Land, level 5, the surviving continue and the local controls. The Windows guest ran under Wine in private test namespaces. The physical online check remains open.
- `COOP_CAPTURE=1 python3 tools/arena_window.py encore` was interrupted in combat. Verified the isolated display belonged to that exact test and resumed the driver's Encore checks there. The Continue screen correctly showed Peach x2 and Marth at level 9 on Final Destination. Confirmed two matching attempts with 1/1/2/1 stocks and 0% starting damage, recap controls, one continue, no retry offer after exhaustion and identical scores. Closed the private window and verified the harness exited. This was a recovered run, not an uninterrupted one.
