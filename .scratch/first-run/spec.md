# First playable Run

Status: ready-for-agent

## Problem Statement

Two friends want a reason to protect each other across a series of fights. Independent matches erase the cost of taking damage and give the team nothing to decide between fights.

## Solution

Play two private 2v2 Encounters against different CPU pairs, with one Rest between them. Both players see who needs healing and agree on whether to spend the last Heart. Finish together and immediately try again.

## User Stories

1. As a player, I want to connect once so my friend and I can stay together through the Run.
2. As a teammate, I want our chosen fighters to stay on the same side so we can plan team saves.
3. As a survivor, I want to finish a 1v2 so I can keep our Run alive.
4. As a teammate, I want to see both damage values and remaining Hearts so we can weigh the cost of healing.
5. As a player, I want to confirm the same choice as my friend so neither of us can accidentally spend the Heart.
6. As a player, I want the next fight to reflect our choice and show new opponents so the first win matters.
7. As a team, we want an unmistakable victory or defeat and a fresh retry so we can play again quickly.
8. As a player, I want a clear interruption message if our clients disagree so I never keep fighting a different match from my friend.

## Implementation Decisions

The [campaign boundary](../../docs/adr/0001-campaign-boundary.md) separates fighting from Run progression. Start with a small C++17 rules module usable in a standalone test and a native game build. No game image or network connection is needed for the rehearsal.

Use fixed CPU pairs and one stock each for the rehearsal. The following values are reversible playtest defaults.

- Both players start at 0%. The team owns one Heart. A team defeat ends the Run immediately. A final win skips Rest.
- After a nonfinal win, survivors keep their damage. For testing only, a knocked-out teammate returns at 100% before healing. Revisit this rule with the owner after the first playtest.
- At Rest, save the Heart or spend it to reset one teammate to 0%. Both players confirm the same choice. A disagreement leaves the team at Rest with the Heart intact.
- Discard stale or duplicate results and confirmations. Never count a disconnect as a victory. A fresh Run resets damage, Hearts, confirmations and Encounter progress.

## Testing Decisions

Drive the public Run interface with confirmed results and Rest choices. Compare observable outputs with these examples. Reuse the same cases for two clients. This is a new repo with no earlier game tests.

| Result of first fight | Rest choice | Start of second fight | Hearts left |
| --- | --- | --- | --- |
| Win at 37% and 81% | Save | 37% and 81% | 1 |
| Win at 37% and 81% | Heal second player | 37% and 0% | 0 |
| First player out, second wins at 81% | Save | 100% and 81% | 1 |
| Both out, CPU team wins | No Rest | Defeat | No next fight |

Also replay a result twice, swap port order, disagree on healing and send an old confirmation after restarting. Verify actual starting damage on both machines before calling the online path playable.

## Out of Scope

Full roster, random scheduling, difficulty curve, trained AI, extra challenges, save files, reconnect support and public matchmaking.

## Further Notes

The [one-window prototype](../../docs/play.md) exercises this loop with two local seats. Remote acceptance still requires separate computers.

The [game brief](../../docs/game-brief.md) describes the next milestone. The [platform map](../platform/map.md) owns engine selection. Offline progress does not depend on that choice.
