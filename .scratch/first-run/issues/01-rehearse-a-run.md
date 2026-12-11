# Rehearse a Run without launching the game

Status: resolved

Blocked by: none

## What to build

A developer can feed two scripted match results and a Rest choice into a small executable and read exactly what each teammate would see before the next fight.

## Acceptance criteria

- [x] One documented command builds and runs the rehearsal without game data or external services.
- [x] The [spec examples](../spec.md) pass through the public campaign interface, including victory, defeat and a teammate returning.
- [x] Replaying a result, disagreeing at Rest or changing port order cannot spend a second Heart or swap damage.
- [x] A fresh Run ignores confirmations from the previous attempt.

## Comments

2026-12-11 — [Offline rehearsal](../../../README.md#try-a-run) passed `make rehearse` and `make -B test` with GCC. Also passed `make -B test CXX=clang++ CXXFLAGS="-O1 -g -Wall -Wextra -Wpedantic -Werror -fsanitize=address,undefined"`. Covered both endings, Carryover, either heal target, a returning teammate, disagreement and revoting, port reversal, duplicate and stale events, malformed scripts, disconnect and restart. These are scripted stock outcomes in one process. No live match or transport was exercised.
