# Earn Hearts through random teamwork challenges

Status: resolved

Blocked by: 04

## Acceptance checks

The same seed gives both players the same goals without changing existing opponents or stages. Offer one optional challenge per three nonfinal fights. Show the goal before combat, on screen during the fight and at Rest with its outcome. A confirmed success gives exactly one shared Heart before voting. A miss costs nothing. Keep Clean Sweep separate. Cover retries, carryover, revived teammates, stale reports and a fresh Run.

## Comments

- Added a separate seeded shuffle per Run, so the original opponent and stage order is unchanged. One goal per trio, no adjacent goals, all four types in Standard. Guard chooses its target by random draw. All amounts are playtest values.
- `make test test-pads test-classic-room` passed. Checked 384 seeded schedules, damage and time boundaries, reversed port order, free revival, zero inventory, delayed reports, duplicate votes, fresh starts, four difficulty policies and peer rejection of different challenges, inventories or awards.
- `make challenge-preview SEED=33811` uses the campaign model to list four goals offline. The two-fight rehearsal stays unchanged.
- Inspected the lobby, loading screen, combat reminder, Rest vote and continue screen in a shared-screen practice session using seed 33811. Both survived, earned the fourth Heart, split the vote and spent one Heart on P1. The next fight began at 0% and 8% with three Hearts. This check used scripted combat and virtual keyboards.
