# Navigate the Rest sanctuary together

Status: resolved

Blocked by: 08, 09

## Acceptance checks

Make healing and the exit visible, show the next team and a record of defeated opponents. Preserve the quick vote, split decisions, zero Hearts, challenge bonuses and single-controller play. Verify the transition in real local clients.

## Comments

- Added a three-station sanctuary to Classic. The portal saves, the two Hearts show current damage and target, and the last defeated team and next matchup are visible. Each player moves a light between stations. Decisions still use the existing confirmed ballot. The screen uses the game's current music and host menu chimes.
- Hold up for the full defeated roster with team stats. This view is local and suppresses new votes until release. The two-fight rehearsal retains its old controls.
- `make -j4 test test-pads test-classic-room` passed. The new sanctuary test covers all 25 wins, defeat and continue, duplicate reports, split votes, restart, holding buttons across entry, and saving with zero Hearts in Solo.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 python3 tools/arena_window.py practice` passed with two Linux clients on Xvfb. Reviewed the sanctuary, roster and split vote images. Opening the roster with movement and confirmation held did not spend a Heart. The team earned a fourth Heart, split the vote, agreed to heal P1, entered at 0% and 8%, lost and continued. Both recorded replays and scores agreed.
- `COOP_CAPTURE=1 python3 tools/arena_window.py setup` passed on the rebuilt Linux host. A single confirmation at the portal kept all three Hearts and carried a revived P1 at 100% and the CPU partner at 59% into fight two. Inspected the actual Solo screen. These virtual runs used silent output, so the mix still needs a listening check.
- `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` verified the paired Linux host and Windows ZIP at build 70375311b109ad1299820991. A real remote session is still outstanding.
- `COOP_TEST_CLASSIC=1 COOP_CHECK_COMMANDS=1 tools/native/wine.sh native` passed. The packaged Windows guest under Wine and Linux host completed a bonus, split vote, heal, wipe and successful continue. Zero desyncs across three fights with 409 simulated drops and 1,301 rollbacks. Median ping was 80–83 ms. Both clients ran on this machine.
