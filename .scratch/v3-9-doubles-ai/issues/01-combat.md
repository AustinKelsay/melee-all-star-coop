# Spike A — Doubles combat intelligence

Status: resolved
Blocked by: none

## Acceptance checks

- Pro seats react to a nearby attack, preserve recovery and finish edgeguards. Solo partners rescue P1.
- With Team Attack enabled, guard outgoing Pro attacks in the teammate's path.
- Solo P1 can switch tactics with the D-pad and see brief feedback at all six HUD sizes.
- Verify the frame history, unit suite and private Linux host build.

## Comments

2026-12-19 · Local Linux verification on the pinned v1.0.70 checkout.

### Behavior for review

- Defense precedes rescue, tactics, edgeguard retention and ordinary lane splitting. A facing attack within 16 units and 10 vertical units can pull either Pro seat off an incumbent. Closer threats win. Ground contact or normal aerial motion 25–34 over the main floor is required. Below-zero air, offstage air, cliff options and airborne special states retain their previous target unless it is gone.
- Ground and aerial attacks use 0x2C–0x45. Grabs use 0xD4 and 0xD6. Character states start at 341 with exclusions for movement, shields, transformations and other inactive actions. Checked the pinned host and [libmelee actions](https://github.com/altf4/libmelee/blob/master/melee/enums.py) and [SlippiStats character tables](https://github.com/Walnut356/SlippiStats/blob/main/slippistats/enums/state.py). These are motion heuristics. No per-frame hitbox information is available to this filter.
- Rescue uses a 16-unit radius, preferring an actual holder or facing attacker. Capture states are 0xDF–0xE4, 0xE7–0xE8 and throws 0xEF–0xF3. Hitstun uses replay flag x221C_b6, damage 0x4B–0x5B or tumble 0x26. A vulnerable incumbent is airborne below zero, at 100% or more, or in special fall 0x23–0x25.
- Team Attack gates the live-ally guard. It covers 0–14 units strictly ahead and ±8 vertically. For a low, offstage, ledge-catching or hanging ally, or a helpless ally within six units of the edge, extend to 24 ahead and −18 through +8 vertically. Clear A and Z, B unless upward at least 0.5 and at least as strong as horizontal, and both C axes on deflection of at least 0.5. Preserve Zelda's return transformation. Filter the due pad before caching it.
- Solo commands use P1 rising edges, a game-tagged local shared word and a 150-frame callout. Split resets each fight. Safe prefers onstage opponents, uses nearest at 100% and brakes plain outward movement in the last 8 units of floor, increasing to 14 at 100%. This is separate from Team Attack. Main floor half-widths are 87.75, 56, 77.27, 69.25, 71, 68.4 and 85.57 for stages 3, 8, 28, 29, 30, 31 and 32. Checked the N64 endpoints against the local scaled collision data. Moving platforms are not modeled.
- Rival targeting and guard lookup use the preceding frame in the existing history with no new network messages. Split never overrides a close attack or vulnerable incumbent. Target changes still respect queued model inputs, so a switch does not guarantee a dodge.

### Evidence

- Red tests reproduced missed blindsides, special-state false positives, missed rescues, unsafe pursuit and the sloped-floor case. Added corrected-frame, mirrored seat, duplicate poll, input, command and HUD checks.
- `PATH="$PWD/.local/remote-env/bin:$PATH" make test` passed all C++ and rehearsal checks and 297 Python tests with no skips. `make test-hud` passed 2,308 frames at six sizes. `make test-pads` passed with simulated devices, including Solo Pro and numbered CPU polling on adapter port 4. The partner suite also passed Clang AVX2/FMA with AddressSanitizer and UndefinedBehaviorSanitizer.
- Reversed the prior Pro patch in the pinned upstream checkout, verified the new patch with `git apply --check`, applied it and verified reverse application. `bash tools/arena/build.sh` linked melee_source. The first rebuild emitted a third-party SlippiGame.h typedef warning. The final incremental build was clean.
- `git diff --check` and `python3 tools/next.py` passed. No physical controllers, running two-client match, Windows build or remote session tested.
