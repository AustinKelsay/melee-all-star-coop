# Earn new teamwork goals and see progress

Status: resolved

Blocked by: 10, 11

## Acceptance checks

Add meaningful optional goals using outcomes both clients can verify. Keep challenge and career progress separate from prediction. Make progress visible in play. Test retries, splits and duplicate results.

## Comments

- The optional Teamwork goal set keeps the same challenge fights and number of Hearts. Stand Together is joined by Fast Friends (both finish within 60 seconds), Cover Me (both survive and at least one gains at most 10%) and Double Guard (both survive and each gains at most 40%). These are playtest thresholds. Off removes fight goals independently of Clean Sweep. Existing seeds keep Classic goals by default.
- A single evaluation uses the reported simulation time, stocks and change in whole percent. No predicted stats feed this decision. The Sanctuary shows the settled result, and holding up shows the count of goals met. Wipes leave the offer open for a retry. Older records still load under Classic goals.
- `make -j4 test test-pads test-classic-room` passed, including the 3,600-frame boundary and a frame late, revivals, carry, split ballots, duplicate results, goal-free Runs, saved records, invitation round trips and 7 paired room configurations. Repeated the disputed reward test with Teamwork. Neither client advanced the tally before agreement.
- `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed with a248065e7d4960d060ca59b1. No real remote player or physical pad in these rehearsals.
- `COOP_CAPTURE=1 python3 tools/arena_window.py setup` passed. The menu, both engines and both v3 record events agreed on Themed plus Teamwork. The CPU partner won after P1 fell. The Sanctuary showed the KO, the team kept three Hearts, and the second fight started at 100% and 147%.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_TEAMWORK=1 python3 tools/arena_window.py practice` passed. A 364-frame opening win earned one Heart. The team split the ballot, agreed to heal P1, started at 0% and 8%, lost and continued. Reviewed the in-game goal text and result on a private display.
- `tools/arena/challenges.sh "$PWD/.local/disc.iso"` passed all nine two-client combat cases. Both clients awarded Fast Friends, Cover Me and Double Guard on fixed seeds. All earlier Classic tests still passed, including a missed Quick Clear. One earlier suite process exited during teardown of the fifth fixture. Its replay checked out and a full rerun passed.
- `COOP_TEST_TEAMWORK=1 COOP_TEST_CLASSIC=1 COOP_CHECK_COMMANDS=1 tools/native/wine.sh native` passed. The packaged guest under Wine and Linux host agreed across three matches, a Fast Friends reward, a split heal and a continue with 410 simulated packet drops, 1,304 rollbacks and zero desyncs.
