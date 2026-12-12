# Rehearse the same bonus fight through a native continue

Status: resolved

Blocked by: 41

## Acceptance checks

Match the diagnostic result with the recap for an open goal, final wipe, missed goal and payout. Play through a wipe and a shared continue on an unassisted native pair. Check both replay streams, match settings, signatures, fresh clock, unchanged Hearts, challenge counts and no duplicate progress. Keep old records readable. Preserve the working pair.

## Comments

- The earlier recorded native wipe failed the new payout check. Added failing state checks before sharing the review row's outcome between the diagnostic and the recap. Neither wipe counts as a settled bonus. Previously earned and missed goals retain their report labels. Career data, inputs and rollbacks are unchanged.
- `COOP_CAPTURE=1 COOP_TEST_SWEEP=1 COOP_TEST_GOAL_RETRY=1 COOP_TEST_CLASSIC=1 COOP_TEST_RULES=1 tools/native/wine.sh native-live` passed on a Linux host and packaged Windows guest under Wine, with scripted inputs in isolated profiles. Fast Friends was open after 705 frames. One continue restored the same rules and opponents, all starting percentages at zero and a fresh clock. After 673 frames with no continues left it was unfinished. Both recaps and both pairs of replay files agreed. Three Hearts stayed intact. The record reader found two attempts of fight 1, no bonus and zero settled goals on each side. Both post-game signatures matched. The simulated link had 131 drops and 52 rollbacks.
- `tools/arena/challenges.sh` passed nine two-client headless rehearsals, one success per goal plus Quick Clear timing out. `make -j4 test test-pads test-classic-room test-classic-presets` passed with 57 Python tests and 3,888 invite combinations. Rechecked 26 saved Standard scenes with `python3 tools/full_classic.py PATH_TO_TEST`. The 144 seeded route previews matched. Linux and portable Windows preflight passed with 554da1676ba789cd195eb972.
- `COOP_CAPTURE=1 COOP_CHECK_COMMANDS=1 COOP_TEST_SWEEP=1 SANCTUARY=walk COOP_TEST_CLASSIC=1 COOP_TEST_TEAMWORK=1 COOP_TEST_WALK_SPLIT=1 tools/native/wine.sh native` verified the complementary win on the same build. The Windows check, join and report commands passed. Both seats agreed on the reward, split and heal. There were 224 simulated drops and 332 rollbacks including 64 inside Sanctuary. No physical pad, separate Windows machine or real Internet guest.
