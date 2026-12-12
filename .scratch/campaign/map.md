# Co-op campaign direction

## Destination

Give two friends a choice of three campaigns built on the same fights, shared healing and teamwork.

## Decisions so far

[Mode order and shared rules](issues/01-direction.md) are captured in the [game brief](../../docs/game-brief.md). The [Classic campaign](spec.md) is playable locally and in private rollback rooms. The [two-fight rehearsal](../first-run/spec.md) remains available for quick setup checks.

## Classic playtests

The [trophy collection](issues/17-gallery.md), [map](issues/18-map.md), [awards](issues/19-awards.md), [cosmetic choice](issues/20-cosmetics.md) and [recap](issues/21-recap.md) are playable. The [full rehearsal](issues/22-full-run.md) and [visual guide](issues/23-guide.md) are complete.

- For a short Solo test, run `make solo LENGTH=7 DIFFICULTY=easy SEED=33811 LINEUP=themed GOALS=teamwork FINALE=encore`. Try Clean Sweep with X before Ready, then watch the goal card during the fight.
- For a hosted run, try `make native-classic SEED=33811 GOALS=teamwork` with the matching Windows kit. Use the [pairing instructions](../../docs/native.md) and [Teamwork card](issues/43-teamwork-card.md). The repeatable [continue test](issues/42-retry-goal.md) uses isolated scripted clients.
- The [two-computer playtest](../native/issues/04-live.md) still requires two people. The [morning check](issues/16-release.md) remains separate.

## Current priority

[Make Classic feel like Melee](../../docs/game-brief.md#next-milestone--classic-should-feel-like-melee) before starting Adventure. [Picking a Heart](issues/70-pickup.md) now updates [the fighter’s damage display](issues/71-items.md). The [fighter grid](issues/72-select.md) supports changing picks and team colors. Try it with a physical controller. Next, review [fights, transitions and results](issues/73-flow.md).
