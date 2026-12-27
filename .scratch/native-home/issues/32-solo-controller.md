# Give the private Solo player a fair opening, a bonus attempt and a way back

Status: resolved
Blocked by: none

## Acceptance checks
- Defend before the opening screenshot without counting defense as an attack.
- Pursue the live Sanctuary course, return to the Heart and check both balances before treatment. Leave safely after a miss.
- Check both distant Falco recoveries and keep closer launches and Fox working.
- Verify an ordinary private campaign and distinguish replay decisions from live outcomes.

## Comments
- Baseline series JHBB4q at 4e3d796. Eight of 16 fights took damage before movement or attack. Fox walked past Target Rush at 141% with no Hearts. Falco fell short twice on Kongo Jungle 64.
- Added failing private controller tests for the countdown, missed jumps, distant Falco inputs, reward and expiry, balance disagreement, and report evidence. Rebuilt with `PLAYTEST_AFTER_BUILD=0 make engine-rooms`. The extra frame observations are gated to the private local player. No change to the campaign rules or human controls.
- `make playtest PLAYTEST_ARGS="--checks campaign --live --record"` on build 62041b318f7fd40b692cf572, session 20261227T185841076560Z, seed 2451530730. Fox defeated Yoshi and Kirby and lost to Link. All 14 local recordings agreed. Shield was active on frames 0–50 in all five fights. No damage before movement or attack. 30 Mistral calls, no timeouts. Different opponents make this directional evidence.
- Replayed series JHBB4q Falco samples through Player.burst. The controller chooses inward Side-B above the left and right edges on the two failed returns. Tested low, close and already launching states separately. The current live Run picked Fox, so these exact Falco returns are decisions checked offline, not proof of a successful landing.
- A simulated movement driver cleared all four layouts at three sampling rates against the real TargetRush scoring code. The first separate in-engine rehearsal moved the course to the first win and expired after two hits. The controller confirmed no reward, healed normally and left. Short hops and sliding missed the third target. Start jumping earlier and hold through jump squat in game frames.
- Rehearsed with two disposable local clients, a 300% CPU and an arranged first Sanctuary at 141% with zero Hearts. Both scripted attempts cleared all five targets, spent the new Heart and exited at 0% with zero Hearts. Seed 1357797524 used the same layout as the baseline. After waiting for movement to stop, seed 678618910 cleared a second layout by frame 317, voted on frame 450 and showed the Heal prompt. Live Mistral read one Heart and selected Heal on this saved image. These fixture changes were confined to throwaway builds. The normal live Run ended before Target Rush.
- `PATH="$PWD/.local/remote-env/bin:$PATH" make -j3 test` passed the native checks and 410 Python tests. Local evidence in .local/playtests/fixes32. No physical controller or remote multiplayer session.
