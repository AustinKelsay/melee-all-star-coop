# Give every short Trial a different goal

Status: resolved
Blocked by: none

## Acceptance checks

Scout three different objectives on a short route. Avoid back-to-back repeats at deck boundaries and leave the Classic, team and stage draws unchanged. Cover every goal set, longer Runs, and both branching modes. Show the new goal in the same preview and live status as other challenges.

## Comments

See the [campaign plan](../spec.md).

- `make -s build/test-adventure && build/test-adventure` first failed on a repeated offer, then on missing Stay Close text. It now checks deck and boundary variety on 4,320 combinations including both modes, all goal sets and three lengths. The Stay Close checks include unequal carryover, exactly 15 points, a 16-point gap, recoverable live status, both KO orders and player order. The normal Classic goal deal is unchanged.
- Repeated the public `build/rehearse --route` survey of Easy seven-fight Adventure with Classic goals and Shuffle on seeds 1 through 100. Duplicate right-hand goals fell from 55 routes to 0. Previously 37 routes repeated the same goal on consecutive forks. Now none do. A separate local stress pass drew 90,000 Extended routes across the three enabled goal sets.
- `build/test-roguelike` and `PYTHONPATH=tools:tests python3 -m unittest test_full_classic test_journey_commands` passed after the new independent replay check first failed with an unknown goal. `make -s -j3 test-journey-presets test-classic-presets` passed for 7,776 presets per mode. These are offline checks. Actual fights and the current pair are covered in [05](05-playthroughs.md).
