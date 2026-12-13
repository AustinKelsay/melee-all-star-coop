# Find a rare forge and combine upgrades

Status: resolved
Blocked by: 03

## Acceptance checks

Offer a seeded rare event with two new distinct upgrades that blend with earlier purchases. Earn a captain bounty on a confirmed win. Check offer visibility, payoff timing, meaningful combinations, duplicate packets, reset, coin and health limits, and the grid of eight upgrades. Keep the final shop and last event useful.

## Comments

See the [campaign plan](../spec.md).

- The first Forge checks found no rare offer, and the first receipt and preview checks lacked bounty evidence. `build/test-adventure` now checks 500 seeds for each length, including absent Forges, every eligible location, unchanged regular shop offers and no Forge at the final stop. The featured seven-fight seed 33811 offers a Forge before fight four. Seed 1 places one before fight two.
- `build/test-roguelike` exercises actual purchases, the free choice, a split gift vote, stale messages, the high bit of the next decision, savings from one coin to the cap, Second Wind plus Rescue Bell, lost fights, continues and duplicates. `build/test-room-hearts` checks the guide, preview and payout text. The new `build/test-roster-prompt` Forge hint check failed before adding the map tip and now passes.
- `make -j2 test test-pads test-classic-room test-desktop-pads test-journey-presets test-classic-presets` passed, including 132 Python tests and 11,664 presets in each mode. The final rules hint passed the focused rebuild and Linux preflight. Opened the Forge in isolated Solo Practice on the featured route and inspected the map, eight upgrades, offers and Sanctuary at 16:9 and 4:3. The Captain loss kept the Charm, then its win paid the two-coin bounty once and healed up to 20%. More replay and guest evidence follows in [05](05-playthroughs.md).
