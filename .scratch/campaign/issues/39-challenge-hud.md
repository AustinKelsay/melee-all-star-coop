# See the goal change as the fight plays out

Status: resolved

Blocked by: 38

## Acceptance checks

Show a clear, compact, read-only comparison against each existing goal using game frames and player identity. Count carried damage correctly, keep time independent of pauses, handle one early KO, and do not change the reward before or after peer confirmation. Verify both sides of the timing and damage cutoffs, correction of a sampled frame, reversed seats, no stale meter in Rest or a continue, and goals Off. Play at both aspect ratios with a simultaneous named duo, in Solo and on both private clients.

## Comments

- Added failing checks for corrected and incomplete post-frame samples, timing and percent boundaries, a missing partner, port order and inactive goals. The live card and confirmed result now use the same rules. Only the final synchronized report can settle an offer. The readout uses the latest available replay frame, which can lag during rollback.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed including simulated seats with pending, rejected and retried results. Host and portable builds passed `make native-preflight`, `PYTHONPATH=tools python3 -m native.check_portable` and the 144-route comparison on 4b943e18009b17d28f095c01. The extended replay audit matched end frame + 133 with the elapsed count for every goal across saved 7, 13 and 25-fight Runs.
- `COOP_CAPTURE=1 python3 tools/arena_window.py milestone` passed. Inspected Across Time alongside Quick Clear, 42s left at 16:9 and 41s left at 4:3. Both local Practice seats agreed on the payout.
- `COOP_CAPTURE=1 SANCTUARY=walk COOP_TEST_CLASSIC=1 COOP_TEST_TEAMWORK=1 COOP_TEST_WALK_SPLIT=1 tools/native/wine.sh native` passed. Host and packaged Windows guest showed 59s left and agreed on 364 frames and one reward, four Hearts through a split, then three and 0% / 8% after healing. 228 simulated drops and 332 rollbacks including 64 in Rest. Saw the guest's P2 trophy landmark text run into the left edge of the panel. Follow up with the Clean Sweep display.
- `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 SANCTUARY=walk python3 tools/arena_window.py setup` passed. The live Fast Friends countdown switched to P1 KO. The CPU won after 3,728 frames at 82%, the team received no bonus, and healing P1 left two Hearts. Captures are in the ignored Teamwork folder. These are isolated scripted tests with no physical pad or remote player.
