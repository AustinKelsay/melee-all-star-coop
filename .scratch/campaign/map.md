# Co-op campaign direction

## Destination

Give two friends a choice of three campaigns built on the same fights, shared healing and teamwork.

## Decisions so far

[Mode order and shared rules](issues/01-direction.md) are captured in the [game brief](../../docs/game-brief.md). The [Classic campaign](spec.md) is playable locally and in private rollback rooms. The [two-fight rehearsal](../first-run/spec.md) remains available for quick setup checks.

[Native Solo selection](issues/75-native-select.md) uses the installed Direct roster. Classic takes Start and supplies the private fight. The [Doubles prototype](../../docs/play.md#native-team-select) routes both players’ coins to the private fight with matchmaking disabled.

## Classic playtests

The [trophy collection](issues/17-gallery.md), [map](issues/18-map.md), [awards](issues/19-awards.md), [cosmetic choice](issues/20-cosmetics.md) and [recap](issues/21-recap.md) are playable. The [full rehearsal](issues/22-full-run.md) and [visual guide](issues/23-guide.md) are complete.

- For a short Solo test, run `make solo LENGTH=7 DIFFICULTY=easy SEED=33811 LINEUP=themed GOALS=teamwork FINALE=encore`. Try Clean Sweep with X before Ready, then watch the goal card during the fight.
- For a hosted run, try `make native-classic SEED=33811 GOALS=teamwork` with the matching Windows kit. Use the [pairing instructions](../../docs/native.md) and [Teamwork card](issues/43-teamwork-card.md). The repeatable [continue test](issues/42-retry-goal.md) uses isolated scripted clients.
- The [two-computer playtest](../native/issues/04-live.md) still requires two people. The [morning check](issues/16-release.md) remains separate.

## Current priority

[Adventure](issues/90-paths.md) and [Roguelike](issues/91-roguelike.md) are optional campaigns in the [local launcher](issues/92-menu.md) and [private invites](issues/93-invites.md). See [playthrough evidence](issues/94-playthroughs.md) for the tested builds and limits. Next, judge the feel of route choices, healing and retries on a physical controller. Keep the [couch](issues/74-feel.md) and [two-computer](../native/issues/04-live.md) checks separate from virtual rehearsals.

[Classic polish](../../docs/game-brief.md#next-milestone--classic-should-feel-like-melee) continues across campaigns. Local reselect [keeps applied rules](issues/88-reselect.md), and Sanctuary [shows the confirmed damage](issues/89-hud.md) even when a fighter is off camera. [Picking a Heart](issues/70-pickup.md) now updates [the fighter’s damage display](issues/71-items.md). [The Heart follows its recipient](issues/82-heart.md) when the team agrees. The [exit arrow](issues/83-portal.md) follows the portal. [Heart labels, pickup timing and room sounds](issues/87-sanctuary.md) help with healing and leaving. Hold Z for the detailed result. Keep the [fighter grid](issues/72-select.md) as a fallback. Try the [Solo prototype](../../docs/play.md#native-solo-character-select) with a physical pad. The [two-seat prototype](issues/76-native-team.md) passed isolated checks. [Rules](issues/77-native-rules.md) opens on the roster with a [live preview](issues/85-roster.md) of the Run or practice matchup. [Fight transitions](issues/73-flow.md) show the game’s intro and finish. [Sanctuary music](issues/86-flow.md) begins on the room title and continues into play. Use the [Linux shortcut](issues/78-launch.md) to start Solo or couch Classic in a window or [fullscreen](issues/80-handoff.md). The [results screen](issues/84-results.md) shows a shared retry or new Run with individual confirmations. Next comes the [controller playtest](issues/74-feel.md).
