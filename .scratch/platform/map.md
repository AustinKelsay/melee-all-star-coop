# Online campaign platform

## Destination

Choose a reproducible way to carry two remote teammates from one private CPU fight into the next on Linux.

## Notes

Start from the [Arena playtest](../../docs/arena-check.md). Compare what both peers see. A local dry run can help debug but cannot settle the online question. Record a tested version and a fallback when closing the map.

## Decisions so far

The [two-client Linux test](issues/03-local-transition.md) confirmed that the [private host integration](../../docs/adr/0002-local-arena-probe.md) can change both bots and carry damage. The [two-player checks](issues/04-two-players.md) exercise independent fighter control, CPU edits and votes in both local host orders. The [network simulation](issues/05-network-simulation.md) adds latency, jitter and loss to this isolated link. Melee Unlocked remains a candidate until the [remote Arena test](issues/01-arena.md) passes.

## Not yet specified

Check whether two remote players can edit their own bots between games and retain their identities in either host order. If the room breaks up, investigate a private alternative before changing the player experience.

## Out of scope

Public queues, a matchmaking service, network tuning, custom bot training and permanent installation changes.
