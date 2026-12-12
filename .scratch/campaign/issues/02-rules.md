# Play a reproducible Classic Run from opener to finale

Status: resolved

Blocked by: none

## Acceptance checks

Verify shuffled routes, AI levels, unique Rest votes, shared Hearts, team losses, continues and fresh retries in deterministic tests.

## Comments

- Added failing route, empty Heart inventory and continue cases in sequence. The route test exposed retained votes after a successful Rest. Every new ballot now advances its counter and clears prior votes.
- `make test` passed offline, including 384 seeded campaigns across the three lengths, carryover, split votes, empty Hearts, all four continue policies and stale attempts. No engine or Internet claim from these tests.
- Provisional playtest values are 2/3/5 Hearts and two Normal continues. The final pair comes from a rotating pool of six competitive fighters. The 25-fight route draws a fresh deck after thirteen fights.
