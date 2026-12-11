# Preview the two encounters

Status: resolved

Blocked by: 01

## Acceptance checks

Show the active stage, opponents, challenge and route progress before combat and at Rest. Verify the display against actual match setup.

## Comments

2026-12-11 — `make test` and `tools/arena/build.sh` passed. Drove the Practice desktop action with Xvfb and keyboard events. Verified both route screens, including Rest after a split vote, against the clients’ stage 28 and 8 match setups with opponents 2/20 then 9/7. This covers the local pair.
