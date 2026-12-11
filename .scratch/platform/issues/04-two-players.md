# Can two clients act independently throughout a Run?

Type: task

Status: resolved

Blocked by: 03

## Question

Do separate local clients retain control of their own fighters, change their own opponents and reach agreement over the room link before a Heart is spent? Exercise both host assignments, a split vote, a delayed or missing vote and compare replays. Leave the remote baseline open.

## Answer

Yes for two independent scripted clients on one Linux machine. On 2026-12-11 the [private v1.0.70 host](../../../docs/local-transition.md#two-player-checks) passed both host orders. The host set the initial CPU pair. Between fights, each client edited its own opponent and sent only its own votes over the existing Arena room link.

- Ran `tools/arena/build.sh` and `tools/arena/test.sh <local-disc> <scenario>`. In `duo`, A hosted on port 1. In `swap`, B hosted on port 1. Both fighters retained their distinct inputs and identities through both games. After a split vote and a delayed revote to heal A, the second fight started at 0% and 8% in the first room, then 5% and 0% in the second, in port order. The fights produced a shared defeat and a shared victory. Each room reported zero desyncs. Replays agreed across 3,825 and 10,869 recorded player states respectively.
- In `silent`, B withheld confirmation. Both clients were still at Rest after 180 ticks with the Heart intact and no second setup. In `drop`, B's process exited during Rest. A detected the lost link and interrupted the Run with the Heart intact.
- The original delayed vote caused both fighters to change to the same menu selection in fight two. The probe now blocks character selection while waiting. A departure also used to leave the campaign waiting. Losing the room link during Rest now interrupts it. The checker rejected the old evidence for both defects.
- `make -B test` passed. Repeated both host orders and the withheld vote. Re-ran `save`, `victory` and `mismatch` on the final build and rechecked recordings from all seven earlier scenarios. Both clients agreed on vertical C-stick input from frame zero, even when menu input on frame −123 differed. Character, position, action, facing, damage and stocks agreed from the first countdown frame.

This uses scripted controller inputs and ballots, assisted first opponents at 300%, and one machine in an isolated network namespace. Real players, controller handling, latency, interactive menus and [remote pairing](01-arena.md) remain unverified.
