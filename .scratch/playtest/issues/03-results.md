# Review the Run

Status: resolved

Blocked by: 02

## Acceptance checks

Show individual KOs, damage dealt and taken, and a team result. Test rollback, carryover and retry.

## Comments

2026-12-11 — `make -B test` passed, including a corrected KO after rollback and duplicate results. Ran both fights under Xvfb and checked the rendered loss against `arena_window.verify_scores` and `arena_replay.py` on both local recordings. P1 and P2 each received one last-hit KO. A third CPU loss only counted toward the team. Damage estimates exclude starting damage and followers.
