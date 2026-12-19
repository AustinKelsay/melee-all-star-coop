# The Last Heart

You finish a fight at 112%. Your friend is at 64%. You have one Heart left and three fights to go. Who gets the heal? Can you risk saving it?

Two friends pick their fighters once and take on the roster together. Protecting your partner now changes the odds in the next fight.

## Three ways to play

All three campaigns are playable. Classic stays the default. Adventure and Roguelike are optional playtests.

| Mode | What you decide together |
| --- | --- |
| Classic | Face a shuffled lineup in a straight line. Decide when to spend your Hearts. |
| Adventure | Choose between branches by previewing opponents, challenges and rewards. |
| Roguelike | Plan a route through fights, shops and events. Combine upgrades into a build for this Run. |

## What carries across the modes

- **Fights.** Most Encounters are doubles. Mix in themed teams, waves, powerful solo opponents and milestone fights. Rotate the finale among a character swarm, a boss duo and an elite doubles team.
- **Healing.** Damage carries forward. Share a limited supply of Hearts and earn more through teamwork. For the first version, winning after your teammate falls brings them back at 100% for free before healing.
- **Team defeat.** Easy allows unlimited continues. Normal has a limited supply, Hard has one and Very Hard ends the Run on a team loss.
- **Rest.** Run and jump in the Sanctuary as the selected fighters. Stand on the portal to advance. Include Hearts, upcoming opponents, defeated fighters, music and a portal. Expand it with a map, rewards and team stats.
- **Challenges.** Choose optional goals for the whole Run and get random objectives in individual fights. Missing a goal costs the reward and lets the Run continue.
- **Long-term progress.** Keep records, trophies, achievements and cosmetics. Power upgrades expire at the end of a Run.

## What players can choose

| Setting | Options |
| --- | --- |
| Run length | Short (7 fights), Standard (13), Extended (25) |
| Finale | Elite by default. Encore gives the first rival a second stock. Boss Duo gives both rivals a second stock. |
| Fight goals | Classic by default. Teamwork requires both players to survive. Doubles tests attacks and the gap between enemy eliminations. Off removes fight goals. Adventure then pays the full path reward on victory. |
| Lineup | Shuffle by default. Themed boosts a named duo every third fight, up to level 9. Captains gives the first rival on those teams two stocks in place of the level boost. Left paths cap at level 8. |
| Stage pool | Classic home stages, Curated mix, Competitive |
| AI style | Vanilla, Competitive, Progressive, or optional [Pro and Adaptive](pro-ai.md) for trained rivals. The Plus variants add Luigi, Sheik and Captain Falcon. |
| Solo partner | Level 7 by default. Choose a level or use a trained fighter where supported. |
| Difficulty | Easy, Normal, Hard, Very Hard, independent of AI style |
| Items | Off, Classic, Curated, independent of difficulty and stages |

## Build order

**New campaigns.** The [campaign selector](play.md#app-launcher) keeps all three on the same launcher. [Adventure and Roguelike](play.md#branching-campaigns) share the real roster option, seeded fights, continues and playable Sanctuary. Choose a path before each even fight. In Adventure, choose a Spring, Cache, Shrine or Refuge now, or fight a Trial, Captain, Gauntlet or Summit for Hearts or full team recovery. Roguelike adds a shared wallet, a map of both paths, Captain bounties, 16 upgrades and five synergies that last for the Run. The Armory offers two free tonics to choose from before fight eight. The rare Star Forge offers a choice between saving coins to heal survivors and helping the team recover from a KO. All three campaigns award career credit. Classic also offers single-fight practice.

**Today.** [Classic](play.md#classic) has shuffled 7, 13 and 25-fight Runs, selectable lineup, goals, stage, AI and item rules, rising enemy levels, joint Heart votes, continues and a choice of three doubles finales. Hold a shield trigger at fighter select to preview the actual teams, bonus fights and finale. The [playable Sanctuary](play.md#sanctuary) lets Solo, shared-screen and private rollback players run to a Heart, agree on healing, inspect the defeated roster and route, and take the portal to the next fight. The optional Rest menu still offers the route map, defeated teams and joint healing votes. The original two-fight rehearsal remains available. Both have optional Clean Sweep. Classic also offers [random fight challenges](play.md#fight-challenges) that earn a shared Heart. Solo supports a selectable CPU teammate. [Single-fight practice](play.md#practice-a-single-fight) lets local players replay a seeded matchup at 0% without career credit. Each player’s computer saves [records, eight milestones, three finale marks and five unlockable skies](records.md). Home mix currently covers only six fighters with matching doubles stages. The [two-computer test](../.scratch/native/issues/04-live.md) is still open.

### Next milestone — Classic should feel like Melee

Use Melee’s own screens and controls wherever the installed game supports them. Keep the [fallback grid](play.md#character-select) available. Apply control and transition improvements across all three campaigns. Keep the current builds playable throughout. Check each step with controllers before replacing a default.

1. **Native character select comes first.** The [Solo prototype](../.scratch/campaign/issues/75-native-select.md) uses the game’s cursor and coin. [Try it in a private fight](play.md#native-solo-character-select). The optional [Doubles roster](play.md#native-team-select) supports CPU, couch and private rollback partners. [Isolated re-entry and disconnect checks](../.scratch/campaign/issues/76-native-team.md) passed. Test with real controllers before replacing the grid. Classic owns Start and disables search.
2. **[Native rules and settings](../.scratch/campaign/issues/77-native-rules.md).** [Rules on the roster](play.md#rules-on-the-roster) opens from the game’s glove or Y. The installed Doubles menu fixes its rules, so Classic draws the editable panel. Invited players can review the agreed rules. Check with physical pads before changing defaults.
3. **[Fights, Sanctuary and results](../.scratch/campaign/issues/73-flow.md).** [Between fights](play.md#between-fights), Classic shows Melee’s own VS intro and fight ending. The [Sanctuary theme](../.scratch/campaign/issues/86-flow.md) starts on the room title and plays through the portal until the next VS cue. The [exit arrow](../.scratch/campaign/issues/83-portal.md) follows the light in the Sanctuary. Hold Z for goal details. Entering the portal leads to the next matchup without a second Game! screen. Classic shows [one shared action](play.md#results-and-continues) below the scoreboard. Couch players can withdraw Ready before their teammate confirms. Check the timing and [Heart pickups](../.scratch/campaign/issues/71-items.md) on controllers.

4. **[Launch and playtest](../.scratch/campaign/issues/74-feel.md).** Start from [The Last Heart](play.md#app-launcher), play through Rest and retry without a terminal. Try Solo, couch and a [real two-computer session](../.scratch/native/issues/04-live.md). Record where either player hesitates, presses twice or needs an explanation. Revisit those moments before expanding Classic.

**Next playtest.** Check a full controller Run from the shortcut through a continue and reselect. Try the [new encounters](../.scratch/variety/spec.md) on Boss Duo. Before fight four, see if both players can explain what makes the Captain harder and why they would take the Cache instead. In Roguelike, choose a Forge upgrade and look for its effect in the next Sanctuary. Check whether voting twice feels quick enough. A physical couch session and the private two-computer test remain open.

Starting Heart counts, challenge frequency and thresholds, the Normal continue budget, the mix of special fights and menu defaults still need playtesting.
