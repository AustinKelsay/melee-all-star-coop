# Face themed teams and milestone fights

Status: resolved

Blocked by: 09, 11

## Acceptance checks

Offer a reversible Classic option. Make the special fight clear in the preview and verify both peers build it, including after a continue. Keep current seeds, standard coverage and original launchers usable.

## Comments

- Added Themed as an optional Classic lineup. Choose it with Y in the local lobby or launch with `LINEUP=themed`. Every third fight draws a named duo with one extra level up to 9. Gold stars mark the route and the upcoming team is named before the fight. The usual Shuffle, seed behavior, final elite pair and old records remain available.
- `make -j4 test test-pads test-classic-room` passed. Checked 768 seeded Runs for unique themed teams, no roster repeats within a deck, unchanged default stages and goals, and a repeatable finale. Two simulated seats lost fight 3 of a 25-fight Themed Run, retried the same pair at the same level and finished.
- `tools/arena/test.sh "$PWD/.local/disc.iso" themed` matched three actual fights on isolated Linux clients. Seed 33811 carried 13% and 4%, then 0% and 100% after healing P1. Both replays opened fight 3 on Battlefield with Balloon Club at level 3.
- `COOP_CAPTURE=1 python3 tools/arena_window.py setup` selected Themed with a level 8 CPU partner. Reviewed the rendered settings and confirmed both clients applied the rules. A live Solo record and a rollback record both parsed as Themed.
- `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` verified build f09670c6101d05ba9d8e7338. `COOP_TEST_RULES=1 COOP_TEST_CLASSIC=1 tools/native/wine.sh native-live` passed with the Windows guest under Wine, 100 simulated drops, 22 rollbacks and matching replays. This checks one fight and the invitation on one computer. A remote Windows player remains untested.
