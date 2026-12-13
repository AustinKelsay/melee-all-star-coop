# See trained opponents get stronger as the team advances

Status: claimed
Blocked by: 04

## Acceptance checks

Offer a graduated reaction setting using the selected difficulty and confirmed progress. Explain what players face from Rules through the next encounter. Verify both roster selectors and all campaigns, including ordinary fallback fights and retries.

## Comments

- Added failing route, invitation, record and Rules tests first. `make -j2 test test-pads test-classic-room` passed. Adjusted the additional Adventure and Roguelike room fixtures to use goals Off like the existing split-ballot tests, which expect no fight-one payout. They now check both seats' opponent assignments through the campaign. `make -j2 test-classic-presets test-journey-presets` checked 19,440 presets per mode in both invitation directions and the offline preview. `PYTHONPATH=tools:tests python3 -m unittest test_classic_launch` passed all six examples and launch tests.
- The policy log used the global delay even when the seat had a different delay. It now reads the same per-seat value as inference. Each model replay check looks for all starts in that recorded game, including retargets. Rechecking two fixed Pro attempts passed at 18f and failed as expected for a claim of 38f.
- `COOP_TEST_ADAPTIVE=1 COOP_TEST_MAP_LENGTH=25 python3 tools/arena_window.py solo` passed with Classic grid and `SELECT=doubles MODE=roguelike` on the installed roster. Each started at Competitive, viewed Pro and applied Adaptive with virtual controls. Confirmed the 4:3 and widescreen Rules, fork markers and finale map on build `71ba016086b092e90cca54d3`. The native rehearsal's first run sent input before character select had loaded. It now waits for the same ready frame as the roster exercise.

- Superseded the initial 38–18f prototype after the two `COOP_TEST_ADAPTIVE=1` couch fights. At 38f the first pair lost both stocks with P1 and P2 dealing zero damage. In the retry P4 spent 2,648 of 2,878 recorded live frames in Wait, including a single 2,567-frame stretch. The comparable fixed Pro opener and retry had both trained rivals survive. This test leaves P2 mostly idle, so it can expose stalling but cannot establish a fair human difficulty curve. In the initial mixed Solo finale both attempts at 28f agreed on 12,324 and 2,722 states.
- Kept the underlying model at 18f and stepped the optional campaign delay in single frames. The private host takes the extras from the same encounter rule as the preview. Unmodified Arena keeps its original timing. `make test-classic-room test test-pads` and the focused journey command tests passed. Added a split vote at seed 21 Normal in both branch modes. Only agreement on the second route changes Fox 21f to Yoshi 20f. `build/test-lineup` passed. The new replay diagnostic counts standing Wait separately from input agreement.
- The ordinary couch movement fixture failed the existing attack-input verifier as expected. `COOP_TEST_BATTLE_INPUTS=1` now reuses the moving campaign exercise to drive toward center and attack with both sticks in single fights. This only affects disposable automated rehearsals.

- The 22f whole-pad experiment `50706f5dd77f1fa0db0879c6` exceeded the rehearsal's four-minute wall-clock limit at frame 6,570. P1 had run offstage, P2 waited at the left ledge, and the other pair remained across the stage for much of the match. No final replay for that attempt. Changed Adaptive to delay only the model's view of its opponent. Its own jumps, prior inputs and recovery now keep the trained movement delay. `build/test-partner` verifies 0–4 frames, fresh targets and unchanged self state. Pending a new build, gameplay and replay checks after integrating the adjacent campaign work.
