# Keep the private Solo player in control through slow frames

Status: resolved
Blocked by: none

## Acceptance checks
- Continue steering through live combat updates and checkpoint captures. Never send combat input into results.
- Check Fox and Falco against the recorded edge approaches, with safe attacks and long recoveries still available.
- Keep walking on slow Sanctuary frames until local portal acceptance and require both clients to confirm before proceeding. Bound a stalled walk.
- Exercise the normal private Solo path and report limitations.

## Comments
- Baseline 9024ee6, series veZtVK. Median input gap during 19 combat updates was 513 ms. Four low-damage losses and one incomplete exit after 15 taps.
- Reproduced missing input with a blocked image command for live updates and checkpoints. Added a guard check covering the opening screenshot. The delayed portal test needed 22 taps and failed with the old 15-tap loop. Covered frozen and advancing clocks separately.
- Compared Player.burst on the same position histories and tactics from veZtVK against 9024ee6. The new controller turned back on Fox frames 528 and 177 and Falco frames 171 and 609. On frame 657 it countersteered the rising jump before it could slide under Battlefield. These are input decisions, not rerun landings.
- PATH="$PWD/.local/remote-env/bin:$PATH" make -j3 test passed the native suite and the initial 414 Python tests after updating the checkpoint test to require steering.
- Separate scripted rehearsal with two private clients, seed 1137347332. A disposable build started the CPU at 300% and added 90 ms of delay per Sanctuary frame. One setup lost its display, another lost the fight. The completed walk needed 20 taps at about eight game frames per second. Both clients confirmed exit to fight 2 at 14% with two Hearts saved. The upcoming Blitz modifier adds 60%. Evidence under .local/playtests/fixes33-wYBnzl.
- make playtest PLAYTEST_ARGS="--checks campaign --live --record" on build 62041b318f7fd40b692cf572, seed 1583059750. The outer command stopped while the private controller continued. Rebuilt the finished report with make playtest PLAYTEST_ARGS="--review 20261228T014643711528Z". Fox cleared Donkey Kong and Young Link, lost to Marth. All 14 replay files agreed and 29 requests succeeded. Two confirmed exits after healing. All five fights shielded from frame zero without taking damage before the first move. The estimated median release-to-press gap for 14 mid-fight requests was 50 ms, maximum 64 ms. Six extra checkpoints also kept moving. Directional comparison with different opponents and load.
- The last loss at 47% showed the diagonal arriving at frame 1277, after the horizontal launch at 1274. After the live Run, adjusted the below-ledge aim. Checked all 14 charge samples from that recovery against both versions. The new controller aimed diagonally from 1233 through 1272 and left the earlier successful shallow return unchanged. No claim of a new live landing. Final PATH="$PWD/.local/remote-env/bin:$PATH" make -j3 test passed the native checks and 415 Python tests. No human controller or remote multiplayer test.
