# Rehearse a Run without launching the game

Status: ready-for-agent

Blocked by: none

## What to build

A developer can feed two scripted match results and a Rest choice into a small executable and read exactly what each teammate would see before the next fight.

## Acceptance criteria

- [ ] One documented command builds and runs the rehearsal without game data or external services.
- [ ] The [spec examples](../spec.md) pass through the public campaign interface, including victory, defeat and a teammate returning.
- [ ] Replaying a result, disagreeing at Rest or changing port order cannot spend a second Heart or swap damage.
- [ ] A fresh Run ignores confirmations from the previous attempt.
