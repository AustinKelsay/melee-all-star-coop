# Keep the Solo playtester on the selected outfit and use the available jump and Hearts

Status: resolved
Blocked by: none

## Acceptance checks
- Read the selected outfit after Rules, reject Default and check the applied outfit on both clients.
- Verify the pre-pickup Heart count against the confirmed visit before moving or spending.
- Preserve Fox and Falco's rising jump, recover from distant launches before dropping below the lip, and keep close recoveries working.

## Comments
- Baseline series-vCWOnD on c66155c9bc94e96c0624c3b7. Three of five return frames read 1 for Red 2/4. The 135% Sanctuary observation said one Heart with two in reserve. Four losses followed distant or low Up-B launches.
- Started with failing checks for the outfit prompt, a Sanctuary count disagreement and the four missed recovery sequences. The controller now retries jumps lost to hitstun, waits through takeoff and lift, and budgets one input interval for a fast descent far outside the lip. Tested falling, left and right jumps, close recovery, interrupted input and an incomplete log line. The last Mario launch exposed a takeoff sample still below the previous frame. Added that case and verified the final controller against all four archived losses. This checks the new inputs, not hypothetical outcomes.
- Replayed the eight saved Mistral replies with the identical revised color prompt. The runner accepted all five 2/4 outfits and rejected all three defaults. Verified seven archived top-left Heart balances independently with local OCR against the visit records. The runner now checks the model's integer before acting, including when there are zero Hearts. A second disagreement stops the attempt without pressing a key.
- `PATH="$PWD/.local/remote-env/bin:$PATH" make -j3 test` passed the native checks and 398 Python tests. Private evidence in .local/playtests/fixes29.
- `make playtest PLAYTEST_ARGS="--checks campaign --record"` on 20261227T172440243588Z used scripted choices on two local clients. Red Falco beat Peach, healed from 42% to 0%, and entered the next fight with one Heart. Both recordings show a return from 87 units outside the left edge against Yoshi, followed by a later KO. The two retries fell short and the Run reached Game Over. All ten recordings matched. The last charge crossed under the lip. Added a failing regression for that descent and adjusted the height budget for input delay and acceleration. On those two saved descents the final controller requests Up-B above the platform. Replaying decisions cannot establish whether those stocks would be saved.
- `make playtest PLAYTEST_ARGS="--checks soak --attempts 1 --record"` on the final code. The wrapper exited 143 while the private game continued to completion. Rebuilt the report with `make playtest PLAYTEST_ARGS="--review 20261227T173033948112Z"`. Both replays matched. Falco rose from the right side, returned with Up-B and beat Mewtwo at 73%. The local clip fixes29/recoveries.mp4 shows both sessions, with the final build from 0:27.
- Live screenshot rechecks could not connect to the private Mistral service. Four connection timeouts were followed by a hostname resolution failure. The new Sanctuary prompt still needs live validation. No gameplay rules, network settings, player profiles or remote multiplayer changed.
