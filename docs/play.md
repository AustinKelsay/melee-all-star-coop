# Play on one computer

**Solo** and `make solo` start in **True Solo · Pure 1v1**. In Linux quick play, press **Y** at fighter select to set **Difficulty** and **Partner**. In the full launcher, open **Rules → Match**.

| Partner | Enemy Scaling | What changes | Linux example |
| --- | --- | --- | --- |
| None (Solo) | Pure 1v1 | One rival at a time. Captains and milestones get two stocks. The finalist gets two for Elite or three for Encore or Boss. | `make solo PARTNER=none SOLO_SCALING=1v1` |
| None (Solo) | Classic Outnumbered | 1v1 → 1v2 → 1v3. On a seven-fight Run the groups last two, three and two fights. The third rival is a CPU up to level 5. | `make solo SOLO_SCALING=outnumbered` |
| CPU or Pro | Hidden | Play 2v2. Choose Partner Fighter and a CPU level or use a trained Pro. A missing model falls back to CPU 7. | `make solo PARTNER=cpu` or `make solo PARTNER=pro` |

In True Solo, P1 chooses paths, heals and exits the Sanctuary alone. **Career** saves a 1P Run Card. Paste its `LHRUN.4` code under **Solo Run → Extras** to restore the seed and scaling. Couch and online play stay doubles.

On the prepared Linux computer, open [The Last Heart](#app-launcher) to start Solo or couch co-op. Choose All-Star or Doubles for Classic, try [Adventure or Roguelike](#branching-campaigns), or jump into [Boss Rush](#boss-rush). See the [short play guide](quick-start.txt) for a seven-fight Run, the featured Boss Duo route and the Windows guest steps.

## Featured routes

Run `make routes` to see the choices. These use seed 33811 and the same rules as a regular Classic Run. Pick a fighter and play normally.

| Solo launch | What to expect |
| --- | --- |
| `make solo ROUTE=first` | Seven Easy duels. Meet the opening goal to earn a third Heart. |
| `make solo PARTNER=cpu ROUTE=boss` | Seven Easy fights with Vanilla AI, Curated items and themed pairs. Beat the opening team together within a minute. Peach and Marth have two stocks each in the finale. |
| `make solo PARTNER=cpu ROUTE=doubles` | Thirteen Normal fights with Progressive AI and themed pairs. Try all four Doubles goals, then face Encore. |

Replace `solo` (and any `PARTNER` option) with `classic` for two on one screen or `native-classic` to host. Try `make route-preview ROUTE=doubles` to see the matchups. Change one setting with `make solo ROUTE=boss ITEMS=off` or add `SEED=random` to shuffle. Without a route or other options, Classic still starts a shuffled Standard Run on Normal.

## Boss Rush

Choose **Mode → Boss Rush** in the lobby or run `make solo MODE=bossrush AI=dynamic`. In Pure 1v1, face two-stock rivals and a three-stock finalist. In doubles, a Captain has two stocks and a partner with one. Every third fight and the finale are Boss Duos with two stocks each. On the default seven-fight route that means fights **3, 6 and 7**. Choose 13 or 25 for a longer Run. A clear earns **Boss Slayer**.

The launcher starts with Dynamic rivals and **RL Bosses → All Eligible**. [Install matching policies](#doubles-pro-ai) for trained opponents. Uncovered matchups keep their usual AI.

## Branching campaigns

| Try this from the project folder | What to look for |
| --- | --- |
| `make solo PARTNER=cpu MODE=adventure ROUTE=first SELECT=doubles` | Take a healing Spring or a harder Trial. |
| `make solo PARTNER=cpu MODE=roguelike ROUTE=boss SELECT=doubles` | Take the Star Forge before fight four. |
| `make solo MODE=roguelike ROUTE=first SEED=1` | Take the right path after one win to try the Star Forge. |
| `make classic MODE=roguelike ROUTE=first SELECT=doubles` | Two players choose together on one screen. |
| `make route-preview MODE=roguelike ROUTE=boss` | Read both routes, prices and effects without launching. |

**Before each even fight**, move left or right and press **A**. In Solo, P1 decides. In co-op, both players confirm the same option. A split reopens that choice for free.

**Changing your pick** works at forks, shops and events on the couch. Press **B** while your partner is deciding. On keyboard, P1 uses **G** and P2 uses **K**. A private invite locks each pick immediately.

Hold **Z** to inspect the route. In Roguelike, Z shows your upgrades first. Move left or right while holding it to browse the map. Release and center the stick to resume. If a control stays down, **Release controls** names the player. On the couch, both players must let go. On keyboard, use **A/D**, **F** and **Q**. Couch P2 uses **Left/Right**, **J** and **O**.

Right-hand paths draw a mix of goals in both campaigns. The three short-route offers always differ when goals are on. In doubles, **Stay Close** requires both players to survive with damage gains within 15 percentage points of each other. Going from 60% to 70% and 11% to 36% counts because the gains are 10 and 25. The meter can recover while both players are still in the fight.

**Adventure** offers four types of forks. The left reward arrives before the [Sanctuary](#sanctuary). The right path raises both CPU levels by one and pays after you win.

| Before fight | Take now | Earn in battle |
| --- | --- | --- |
| 2 | **Spring** heals up to 20% per fighter. | **Trial** gives a Heart for meeting the goal. |
| 4 | **Cache** adds one shared Heart to use or save. | **Captain** gives a Heart for winning and a second for the goal. The first rival has two stocks. |
| 6 | **Shrine** brings both fighters to 0% immediately, including a revived partner. | **Gauntlet** offers Double Stakes. Beat a two-stock Captain for two Hearts and earn a third for the goal. |
| 8 | **Refuge** fully heals the fighter with more damage. P1 gets the heal on a tie. | **Summit** starts both teammates at 0% next fight if you meet the goal. Your Heart supply stays the same. |

Short Runs end after the third fork. The pattern repeats every eight fights on longer Runs. If you beat a Captain but miss the goal, **WIN +1 HEART** is the reward for the victory. With goals off, winning earns the full right-hand reward. A continue keeps the chosen fight and restores its original stocks. You get each reward once. Preview both paths with `make route-preview MODE=adventure ROUTE=boss`.

**True Solo Roguelike** offers 21 upgrades. Shared Heart, Rescue Bell and Phoenix Feather need a partner, so they never appear. Star Forge offers Second Wind in place of Rescue Bell. Fighting Spirit replaces Team Spirit and heals 15% below 100%. Pair it with Herbal Tea for Second Serving. Keep goals on for all nine synergies.

**Roguelike.** The full doubles pool has 24 upgrades, including four Cursed Relics. Each lasts for this Run. A **Relic Forge** lets you choose one of two standard upgrades for free. A **Cursed Altar** offers a powerful relic with a drawback or a safe gift of coins or a meal. The opening win pays three coins. Each later trip to Rest pays one. Completing a goal adds two coins and the normal Heart. At a shop, choose one of three items or save your coins. You can also agree on **Reroll Shop** once per visit. Spend one coin to see three fresh offers, then vote again to buy or save. At an event, choose one free gift. Agree on the path first and the item second. A split on the item keeps the agreed fight. The terminal preview shows both paths, then follows the shop path and saves the coins. Its example balances assume you earn every displayed goal.

Before fight eight, take the **Armory** path for a free Giant Brew or Metal Tonic. Both teammates transform for one fight. A rare Star Forge can take the Armory’s place.

Look for the star on the map. A **Star Forge** can appear once per Run, before the last fork. Pick one of two exclusive upgrades for free. On the featured boss route the Forge and a **Bounty** share the path before fight four. Win that fight against a two-stock Captain for two extra coins, even if you miss the goal. Bounties repeat on the event path before fights 10, 16 and 22 when there is another shop ahead.

When no item is affordable, **Save coins** starts selected. You can still inspect all three items. If you press **A** on one you cannot afford, the missing amount lights up and you hear one short cancel sound. Your pick stays open and you keep your coins. At the last shop, a **Spare Heart** replaces Shared Heart at the same price if you have no Hearts and neither a goal nor Heart Seed can supply one before the finale.

**Team Meal** takes up to 30% off each fighter immediately. Check the percentages before deciding. A fighter at 35% goes to 5%. If both are already at 0%, the meal can still cost coins or use your free gift.

| Upgrade | What changes for this Run |
| --- | --- |
| Herbal Tea | Survivors recover up to 10% at Rest. |
| Shared Heart | Spending one Heart also removes up to 35% from the other fighter. |
| Second Wind | A fallen teammate returns at 60% after a win. |
| Team Spirit | Both survivors recover up to 15% each. This stacks with Tea. |
| Coin Pouch | Each trip to Rest earns one extra coin. |
| Heart Seed | Every third trip to Rest after picking it up adds one Heart. |
| Coin Charm (Forge) | After the win pays out, each survivor heals 5% per coin in the wallet, up to 20%. You keep the coins. Coin Pouch helps you reach the cap faster. |
| Rescue Bell (Forge) | Win with one teammate down and both heal up to 25%. The fallen player returns at 75%, or 35% with Second Wind. |
| Power Badge | Both teammates gain 15% attack. |
| Glass Cannon | Gain 30% attack and lose 13% defense unless you own Titan Armor. |
| Titan Armor | Gain 25% defense. |
| Clutch Fang | Gain 25% attack when you start with at most one Heart or either fighter opens at 80% damage or more. |
| Vampire Fang | Survivors heal up to 15% after a win, plus 10% against a Captain or in the finale. |
| Bounty Hunter | Bonus Heart goals pay four coins. Captain bounties still pay two. |
| Twin Shield | Gain 18% defense when both fighters open below 80% damage. |
| Merchant's Crest | Shop items cost one coin less, down to one coin. Rerolls are free unless Soul Tax applies. |
| Momentum Band | Gain 10% attack if both start below 50%. |
| Iron Anchor | Gain 20% defense at zero or one Heart. |
| Scavenger Pack | Earn two extra coins for a Captain, Boss or finale win. |
| Phoenix Feather | Win with a partner down to heal the survivor by 20% and revive the partner at 50%. |
| Blood Oath (cursed) | Gain 35% attack. Both open each fight with 25% extra damage. |
| Fragile Crown (cursed) | Gain 20% attack and two extra coins per win. Lose 20% defense. |
| Greed Pact (cursed) | Take six coins now and pay one less per item. Passive healing after wins drops by half. |
| Soul Tax (cursed) | Take two Hearts now and gain 25% defense. Earn one less coin per win and pay one more per reroll. |

**Nine synergies** activate when you own both upgrades. Team upgrades shows each pair, and the shop flags any offer that completes one.

- **Second Serving** pairs Herbal Tea with Team Spirit. If both survive a win, each heals up to 35% total. A lone survivor still gets the 10% from Tea.
- **Juggernaut** pairs Glass Cannon with Titan Armor for 10% extra attack and removes the defense penalty.
- **Last Stand** pairs Clutch Fang with Second Wind or Rescue Bell for 15% extra defense when Clutch triggers.
- **Blood Rush** pairs Clutch Fang with Vampire Fang for 15% extra attack and 10% extra survivor healing when Clutch triggers.
- **Golden Age** pairs Coin Pouch with Bounty Hunter for one more coin per win and 10% extra attack when you enter a fight with at least four coins.
- **Unbreakable** pairs Iron Anchor with Titan Armor for another 15% defense and 10% attack at zero or one Heart.
- **Crimson Pact** pairs Blood Oath with Vampire Fang. The opening penalty drops to 10% and survivors heal an extra 10% on wins.
- **High Roller** pairs Fragile Crown with Coin Charm or Merchant’s Crest. The defense penalty drops to 10%. At four or more coins, gain another 15% attack.
- **Overdrive** pairs Momentum Band with Power Badge for another 15% attack when both start below 50%.

A continue keeps the chosen fight, Hearts, coins and upgrades. A new Run clears purchases and choices. Adventure and Roguelike costs and rewards are provisional. All four campaigns save career progress. Classic supports [single-fight practice](#practice-a-single-fight).

## Career & Practice

In Linux quick play, open **Career & Practice** on the main menu.

- **Career** shows local records. Use left and right to see medals, your five most recent Runs and the unlock requirements for Sanctuary skies.
- **Trophy Room** shows all 26 fighters. Use left and right to browse, up and down to turn, **A** to zoom and **B** to leave. Gold marks a clear with that fighter. A preview leaves your record unchanged.
- **Practice** lets you choose a fight, Run length, difficulty and team. Press **Start** to choose fighters. The selected matchup starts at normal damage and earns no career credit.

In a full Run, hold **L** or **R** at fighter select to scout the route. Move left and right to see rivals, stages and rewards. A question mark keeps an encounter hidden until you advance. A fork shows both choices. Hold **Z** at fighter select for medals, then press right for trophies. Use up and down to browse, the C-stick to turn and **A** to zoom. Release **Z** to resume. On the medals page, **X** changes the Sanctuary sky.

## Practice a single fight

In local Classic, press **Y** at character select before anyone is ready. On page 2, highlight **Play Mode**. Press **left** for **Full Run** or **right** for **Single Fight**. Press **A** to apply or **B** to cancel. Both choices keep the seed, partner and other rules.

- **Full Run** starts at fight 1. **Run length** sets how many fights you play in order. Heal in the Sanctuary between wins and earn career credit. Press **X** on character select to opt into Clean Sweep.
- **Single Fight** gives you one matchup and unlimited retries. **Matchup** picks the fight. **Run Length** on page 1 changes the list of fights you can choose from. For example, **Fight 3 of 7** plays only fight 3. The gold preview shows the rivals and stage. Applying this mode clears Clean Sweep.

Start at the featured finale with `make solo ROUTE=boss FIGHT=final`. For Full Credit on Battlefield, try `make classic ROUTE=doubles FIGHT=10` on a shared screen. You can add `FIGHT=1` through the last fight number to any local Classic or Solo command. To practice an exact matchup from `make records`, use the same seed and settings. Change `native-classic` to `classic` or `solo` first.

- Play with normal controls. Everyone starts at 0%. Enemy stocks, levels, AI, stages, items and challenges follow the selected route. The team sees the result right after the fight. No prior wins, Hearts, Clean Sweep, Sanctuary, trophies or career credit.
- Press **A** after a win or loss to play the same matchup again. Couch players both confirm. While waiting for a partner, **B** withdraws your Ready. Before readying, P1 can press **B** to return to the menu in Linux quick play. Direct command-line games reopen character select with the last applied practice fight, rules and seed. On keyboard, use **F** and **G** for P1 and **J** to confirm as P2.
- Omit `FIGHT` to open with Full Run selected. The separate `PRACTICE=1` option runs scripted combat and cannot be combined with single fights.

To check both gameplay paths in isolation, run `COOP_CAPTURE=1 python3 tools/arena_window.py fight-solo` and `COOP_CAPTURE=1 python3 tools/arena_window.py fight-couch`. The second test changes fight 9 to fight 10 in the lobby. Both compare the two recordings of each attempt.

## Native team select

True Solo uses the single-fighter grid. Solo with an AI partner, couch and private campaign invitations start on Melee’s Doubles roster. Choose **Fast Grid** in the launcher or use `SELECT=grid` for the fallback. Saved Grid preferences still apply.

| Who’s playing | Launch |
| --- | --- |
| You and a CPU | `make solo PARTNER=cpu ROUTE=first SELECT=doubles` |
| Two on one screen | `make classic ROUTE=first SELECT=doubles` |
| Two computers | `make native-classic ROUTE=first SELECT=doubles` on the host. The guest follows the invite using the matching kit. |

Move the glove with the stick. **A** places your coin. **B** lifts it. On one screen, the yellow **Fight** prompt appears when both fighters are picked. Either player can press **Start**. On two computers each player presses **Start** to lock in. That choice is final. The room never searches for opponents.

- Keyboard P1 uses **WASD / F / G**. Couch P2 uses **arrows / J / K**. Press **P** to start. Tap **NumPad 0** to switch to **J/K/L** for P1 and **NumPad 1/2/3** for P2. Tap again to restore the original layout. On separate computers each player uses P1 keys.
- P1 changes team color with the C-stick or **1 / 2**. Check the heading for the fight color. The local doors can still show red. **Y** opens [Rules](#rules-on-the-roster), including the Solo partner and level. In a private invite the host sets the rules before connecting.
- If a controller disconnects with its coin down before readying, lift that coin with **B** or the keyboard and pick again. To go back to the grid, relaunch with `SELECT=grid`.

## Rules on the roster

In Linux quick play with the private engine, press **Y** before either player is ready to edit the Run. Set **Difficulty** and **Partner** together on the first page. Switch **Partner** from **Off** to **CPU** for doubles. On the second page, choose **Partner Fighter** and **Partner Strength**. Full launcher games and paired invitations keep their agreed rules. Press **Y** to review them and return to the lobby to make changes.

For local editing on the roster, try `make solo PARTNER=cpu ROUTE=first SELECT=doubles`. Move P1’s glove to **Rules** above the portraits. When **Rules** turns yellow, press **A**. **Y** opens the same panel from anywhere on the roster.

- Use **up/down** to select a row and **left/right** to change it. On the first row, choose **All-Star**, **Doubles**, **Adventure**, **Roguelike** or **Boss Rush**. Switching modes loads the preset and keeps the seed, length, difficulty and Solo partner.
- Use the **C-stick** left or right, **L/R** or **1/2** to turn pages. **Run** covers length, difficulty, partner mode in Solo, rivals, stages, specials, items and finale. **Team & Options** covers the partner fighter and level, lineup, bonus goals and single-fight practice. **Encounter Types** lets you choose which special fights can appear.
- Check the starting Hearts, continues, special fights and trained rivals above the list. A range reflects the paths you can take. Single Fight shows the matchup instead. **x2** means two stocks.
- Press **A** or **Y** to apply, or **B** to discard. Switching campaigns or entering or leaving single-fight practice can reopen the roster. Pick your fighters again if it does.
- On keyboard use **W/S**, **A/D**, **1/2**, **F** or **Y** to apply and **G** to cancel. Release the controls before pressing **Start** to fight.
- In a private invite, either player can review the seed and rules before locking in. Press **B** to return. The host chooses the rules at launch.

The private engine draws the campaign rules on the roster. The stock build uses the existing panel below the portraits.

## Native Solo character select

On the rebuilt Linux game, pick **Solo** to go straight to fighter select. Hover over a fighter or place the coin. Flick the **C-stick** left or right (**1 / 2** on keyboard) to cycle that fighter’s outfits. The P1 strip shows the outfit number and names the team colors. Press **B** (**G**) to repick your fighter. In CPU Partner and Couch Co-op the same controls change the whole team’s color. To return Home, lift the coin, release **B**, then hold **B**.

For the separate CPU partner selector, run `make solo PARTNER=cpu ROUTE=first SELECT=native` on Linux. For a short test with unlimited retries and no career credit, run `make solo PARTNER=cpu SELECT=native ROUTE=boss FIGHT=final`.

- Move Melee’s hand with the **stick**, press **A** to place the coin and tap **B** to lift it. **Start** enters the private match once the coin is down. On keyboard use **WASD**, **F**, **G** and **P**.
- Press **Y** to set your CPU partner, level and rules. Flick the **C-stick** left or right (**1 / 2**) to change team color. Read the Classic panel for the team color used in the fight. The game’s portrait shows its regular costume.
- In a full Run hold **L/R** for the route, hold **Z** for trophies or press **X** to toggle Clean Sweep. Settings, guides and match progression still belong to Classic.
- With the coin up, hold **B** to leave native select and reopen the grid. This starts a fresh room with the launch settings. Use `SELECT=grid` to start on the grid.

To repeat the isolated gameplay test, run `COOP_CAPTURE=1 python3 tools/arena_window.py game-select`. It checks both recordings of a single fight and retry. Use `COOP_CAPTURE=1 python3 tools/arena_window.py fight-captain` for a two-stock leader with a Doubles goal. Add `ROUTE=first` to check the Easy Captain shortcut from the grid instead. Both `fight-captain` checks play fight three twice and verify the leader and stocks from both replays.

## Character select

On Fast Grid (`SELECT=grid`), use the stick or D-pad to move your marker around the grid. Press **A** to place it. The tile fills with your player color. **B** lifts your pick. Press **A** again to ready, or use **Start** to ready the highlighted fighter in one press. Each human readies independently. On one screen you can still back out while your partner is choosing. In a private rollback room Ready is final.

P1 flicks the **C-stick left or right** to cycle red, blue and green team costumes before readying. Both fighters wear the same team color. The opponents wear blue unless you choose blue, in which case they wear red. Your player marker keeps its own color. P1 can change the Solo partner and level with **Y**.

On keyboard use **WASD**, **F** to pick and again to ready, **G** to go back and **1 / 2** for team color. Couch P2 uses **arrows**, **J** and **K**. A Windows guest uses the first keyboard layout. Scripted Practice still uses a single confirmation and fixed fighters.

## Solo with a CPU

With the [trained models](pro-ai.md) prepared, try `make solo ROUTE=first AI=adaptive PARTNER=pro`. You control P1 and the team choices. Falco handles P2 in combat. In **Rules**, go one step past 9 on **Partner level** to pick Pro. Switch back to a number to choose any fighter.

In the launcher, choose **Rules → Match → Partner → Pro**. After Go, tap P1’s D-pad to change tactics. **D-Left Split** covers separate rivals. **D-Right Focus** targets the rival closest to you. **D-Up Protect** calls for help against an attacker. **D-Down Safe** favors staying onstage. Each fight and retry starts in Split. Numbered CPUs ignore these commands.

Pros can turn to face a nearby threat, keep an edgeguard or help a grabbed teammate. With **Team Attack** on, Friendly-Fire Guard helps Pros avoid attacking through nearby or recovering allies. You can still hit each other.

With the private Linux host and disc set up, run `make solo PARTNER=cpu` for a shuffled Classic Run. For a short game with unlimited continues and a challenge in the opening fight, use `make solo PARTNER=cpu LENGTH=7 DIFFICULTY=easy SEED=33811`.

- Choose on the [roster](#character-select) or press **Start** to play immediately.
- Press **Y** to choose your partner and CPU level. The default is level 7 Falco. Your partner fights independently and counts toward team challenges. For **Stand Together**, finish the fight with both fighters alive to earn a Heart.
- At Rest, press **A** under a Heart to heal or go straight to the portal to save. Hold **Z** and tap **X** for team stats. Run right to leave. At results, hold **Z** for the recap and release before confirming.

## Two players on one computer

Start in the repo root. With the private Linux host and disc set up, run `make classic` or use `make play` for the two-fight rehearsal. Plug controllers in before launching. Leave Dolphin closed if you want the game to use its GameCube adapter. Keyboard controls work alongside controllers.

For a game on each computer, see the [native rollback playtest](native.md).

## Run settings

When starting local Classic or Solo from the terminal, P1 presses **Y** to open settings. Move **up or down** to select a row, **left or right** to change it. Press **A** to apply or **B** to cancel. On keyboard use **Y**, **W/S**, **A/D**, **F** and **G**. Choose [Full Run or Single Fight](#practice-a-single-fight) first. For Solo, choose `PARTNER=none|cpu|pro` at launch. With no teammate, use `SOLO_SCALING=1v1|outnumbered`. The team rules below describe doubles. Press **Start** in the lobby to begin.

| Setting | Default | Other options |
| --- | --- | --- |
| Stages | `STAGES=curated` rotates four arenas | `competitive` shuffles all five doubles stages. `variety` adds Yoshi's Island 64 and Kongo Jungle 64 to Curated, with six distinct draws before repeating. `home` favors a matching arena for Kirby, Yoshi or a Pokémon when possible. |
| CPU style | `AI=competitive` uses 20XX | `vanilla` uses original AI. `progressive` switches from original AI to 20XX on fight 4, 7 or 13, depending on length. [Dynamic, Pro and Adaptive](pro-ai.md) add trained rivals on marked fights. `dynamic` mixes original CPUs, 20XX and scaling Pro rivals. The Plus variants add Luigi, Sheik and Captain Falcon. |
| Special fights | `SPECIAL=off` | Choose `occasional`, `mixed` or `frequent` in the launcher or on the command line. |
| Items | `ITEMS=off` | `scrambles` reserves drops for Item Scrambles. Off excludes that encounter entirely. `classic` uses all items at medium frequency. `curated` sets low frequency with Mr. Saturn, Parasol, Green Shell, Freezie, Flipper and Bunny Hood plus containers. |
| Lineup | `LINEUP=shuffle` | `themed` puts a named team on every third fight and raises its level by one, up to level 9. `captains` gives the first rival on each named team two stocks at the usual level. |
| Goals | `GOALS=classic` | `teamwork` requires both teammates to survive each bonus fight. `doubles` rewards attacks and quick finishes. `off` removes fight goals and bonus Hearts. |
| Finale | `FINALE=elite` | `encore` gives the first rival a second stock. `boss` gives both rivals two stocks each. You keep one each. |

**All-Star** starts with Classic Variety, Dynamic Pro AI, Mixed special fights, Scrambles Only, Captains and Boss Duo. **Doubles** keeps Competitive (5) and specials off. Under **Customize Rules**, pick Giant Fighters, Metal Rivals, Tiny Swarms, Item Scrambles or Enrage. The Giant leads a normal sidekick. Both Metal rivals are heavier. Each Tiny rival gets two stocks. Scrambles draw from Poké Balls, explosives or Party Capsules. These four types use ordinary CPUs.

**Enrage** requires a trained rival on every offered path for that fight. Look for **ENRAGE** on the route and Sanctuary preview. Pros start at the slower end of the selected Pro Speed range. When a rival loses a stock, surviving Pros jump to the faster end. **RIVAL ENRAGED!** appears once for about 2.5 seconds. A retry resets the delay. If the only Pro goes out first, no one speeds up. The launcher disables Enrage when either player lacks the models or the chosen AI uses ordinary CPUs only.

The opener and final two slots never draw a special. Only Enrage can land on a Captain, including a fork with a Captain option. Only Frequent allows consecutive specials. With Captains and the original four types, a 13-fight Classic Run fits four Mixed specials. Shuffle fits five. To preview all four types, use `make route-preview LENGTH=13 SEED=42 ITEMS=scrambles SPECIAL=mixed LINEUP=captains FINALE=boss`. A replay command can restrict types with a hexadecimal mask. Giant, Metal, Tiny and Scramble use bits 1, 2, 4 and 8 respectively. For example, `SPECIAL=mixed:5` allows Giant and Tiny. Enrage adds hex bit `10`. Use `SPECIAL=mixed:10` for Enrage alone or `SPECIAL=mixed:1f` for all five. A bare frequency keeps the original four. The number of eligible Pro fights depends on the seed, lineup, AI and difficulty.

In Adventure and Roguelike, branching paths can repeat a stage earlier. The lower path tops out at level 8, including on themed fights, so the harder path can reach level 9. With goals off, Adventure still pays path rewards and Roguelike still offers Hearts.

CPU style controls the opposing team and any numbered Solo partner. A Pro partner keeps the same timing at every difficulty. Difficulty sets enemy levels. Home mix uses the original doubles pool and falls back to the regular rotation for most fighters. Every finale is on Final Destination.

Run `make solo PARTNER=cpu LENGTH=7 DIFFICULTY=easy STAGES=home AI=progressive ITEMS=curated` to try the new rules together. Replace `solo PARTNER=cpu` with `classic` for a shared screen or `native-classic` to host online. Online hosts set the rules before inviting a friend. The invite carries the settings to the guest. Use `make route-preview SEED=33811 STAGES=competitive` for a full stage and challenge preview.

## Classic

Choose a length and difficulty on the host. Both local and native launchers take the same options. For example, `make classic LENGTH=7 DIFFICULTY=easy SEED=42` starts a repeatable local game. Leave off the seed to shuffle. The seed appears on the results screen.

| Length | Starting Hearts | Lineup |
| --- | --- | --- |
| `LENGTH=7` | 2 | 14 different opponents |
| `LENGTH=13` (default) | 3 | All 26 fighter slots once |
| `LENGTH=25` | 5 | A second shuffle after fight 13 |

| Difficulty | Enemy CPU levels | Continues |
| --- | --- | --- |
| `DIFFICULTY=easy` | 1 to 6 | Unlimited |
| `DIFFICULTY=normal` (default) | 3 to 9 | 2 |
| `DIFFICULTY=hard` | 5 to 9 | 1 |
| `DIFFICULTY=veryhard` | 7 to 9 | 0 |

**Scout before readying.** At fighter select, hold either shield trigger. On keyboard hold **R**, or **U** for shared-screen P2. Tap left or right to browse, down for the finale, up for the first fight. On Themed routes, tap **A** while holding the guide to jump between named duos. Use **F** on either computer or **J** for shared-screen P2. This also works from the Sanctuary roster and the optional ballot map. You can see cleared fights and the next 1, 2 or 3 fights on a 7, 13 or 25-fight Run. Both sides of a revealed fork are visible. The finale marker shows its rule from the start and reveals the pair when you get close. Stars mark special fights, themed duos and the finale. Hearts mark bonus goals. On a shared screen whoever opened the map controls it. In rollback only your screen changes.

After the map or trophies, release the buttons and center the stick. On the couch both players need to let go. If someone is still holding a control, the roster names them. Once the prompt clears, press **A** to pick or **B** to lift a coin.

These are initial playtest values. By default, stages rotate among Dream Land, Yoshi’s Story, Battlefield and Pokémon Stadium. In doubles the last stop is an elite pair on Final Destination. At Rest, preview the next team and stage before voting. With no Hearts left, P1 can run straight onto the portal.

**Try Boss Duo.** Run `make solo PARTNER=cpu LENGTH=7 DIFFICULTY=easy SEED=33811 FINALE=boss`. Choose **Finale → Boss Duo** in local settings or use the same options with `make classic` or `make native-classic`. Hold a shield trigger at fighter select and tap down to check the last fight. Both rivals show **x2** in the last Sanctuary. Plan for four enemy KOs. A continue resets both teammates to 0% and restores both rivals to two stocks. The earlier fights and bonus locations stay the same as Elite and Encore.

**Try Encore.** Run `make solo PARTNER=cpu LENGTH=7 DIFFICULTY=easy SEED=33811 FINALE=encore`. The last Sanctuary names the rival with the extra stock before you spend your last Heart. For this seed the final pair is Peach and Marth. Peach has two stocks, so plan for three enemy KOs. On a continue, the same rival gets the extra stock again.

**Track the finale.** In Encore and Boss Duo, each gold bar is a remaining stock for that rival. The last stock turns pink. The live display can change during rollback. After the fight, check how many rival stocks you took that attempt. Hold **Z** at results to compare the last attempt with your best in this Run. A retry restores the rival stocks. Run totals still include all attempts.

### Between fights

Watch for Melee’s **VS** intro, then **Ready** and **Go**. After **Game!**, a win before the finale takes you straight to the Sanctuary. The Sanctuary theme starts with the title and continues as you take control. Check your damage and remaining Hearts. No button is needed. Leaving through the portal shows the next matchup. The room theme carries into the transition until the next VS cue.

### Results and continues

Check the banner below the scoreboard before pressing **A**.

- **Retry Fight** at **Continue?** spends one shared continue. Easy has unlimited continues. Both fighters restart the same matchup at 0% and keep their Hearts. The failed attempt counts toward Run totals.
- **New Run** after a victory or final defeat reshuffles the route with the same fighters and settings.
- In [single-fight practice](#practice-a-single-fight), **Retry Fight** always repeats the same fight without affecting records.

Hold **Z** for the Run recap. **Saved** means you kept an available Heart. **No Hearts** means you had none to spend. A dash means there was no trip through the portal. Release the controls before confirming. If you see **Release controls**, let go and wait for the buttons to return. Solo takes one **A** press. In co-op both players confirm. On the couch, press **B** while waiting to withdraw your Ready. Keyboard players use **F / G** for P1 and **J / K** for P2. On separate computers, Ready is final.

### Sanctuary

**Classic default.** Run `make solo LENGTH=7 DIFFICULTY=easy` or `make classic` on the prepared Linux computer. To have automated combat and manual room controls, run `make classic PRACTICE=1 SEED=33811 DIFFICULTY=hard`. The test opener uses weakened opponents. The room loads from your own installation after a non-final win.

1. Move and jump like you do in a fight. Check the next team, stage and CPU level on the right, or at the top on narrower screens. On the native HUD, check the condition next to a bonus Heart. A separate win reward still pays if you miss that goal. **Fight 1 Result** refers to the previous fight. Any goal listed under the upcoming team is for your next fight. An AI partner waits at the tree.
2. Save by going straight to the portal. To heal, tap **A** under a Heart or as you jump through it. In doubles, both fighters start near **P1’s Heart** by the tree. To heal **P2**, move right to the trophies and stop before the portal. Check the number and damage above the Heart. **FULL** means that fighter is at 0%. Shared Heart can still heal their partner. Tap when your button appears, even if you’re about to leave the ring. You can also crouch in the ring for about half a second. If you press **A** or **B** during a crouch, stand up before using the crouch gesture again.
3. A chime and a label over the Heart mark a proposal. Your partner can press **A** anywhere to agree or crouch at the other Heart to suggest it. P1 decides alone in Solo.
4. On agreement, the Heart Container flies to the chosen fighter. Sparks rise around the fighter as their damage counts down. **Already 0%** means spending the Heart would heal neither fighter. Another **A** tap cannot change the recipient. Press **B** to send it back and restore the original percentage. Both players must withdraw to save or switch.
5. Follow **P1 EXIT** to the right. With no Hearts, **P1 TO PORTAL** names the player who can take the team out. The exit label follows the portal when it comes into view. The marker turns gold and sparks rise as the named player approaches. Run into the light to leave. The next fight starts with the selected teammate healed and one fewer Heart, or unchanged damage if you saved. When votes differ, one player can press **A** to accept the other player’s heal. **RESETS VOTES** replaces the arrow while votes differ. If the marked player enters then, the room reloads for a new vote. No Hearts are spent. The other player can explore without triggering the exit.

**Target Rush.** With fight goals enabled, look for five red and white targets in the playable Sanctuary after fight **3** of a Short Run, **4 and 9** of Standard, or **4, 10, 16 and 22** of Extended. This works in Classic, Adventure and Roguelike. Run left of the tree or jump into a target to start the **15-second** clock. Follow the small bullseye arrows to find targets off screen. Either teammate can break them by touching them. On the private engine build, a fighter’s attack can also break a target from beyond touching distance. In Solo, only P1 counts.

Clear all five for **one shared Heart**. Spend it here or save it for later. You can heal and take the portal at any time, even during the countdown. Skipping the round or running out of time costs nothing. Setting fight goals to **Off** or using the Rest menu skips Target Rush.

**Two computers.** The Linux host runs `make native-classic`. Use the matching Windows kit and the usual private invite exchange. Both launchers should say **Playable Sanctuary**. Each computer uses the P1 keyboard column for its own fighter. Hold the guide on one computer and your friend can still move on theirs. Both games must confirm the portal and the choices before healing or advancing. Add `SANCTUARY=menu` for the earlier ballot.

| In the room | GameCube | P1 keys | Shared-screen P2 keys |
| --- | --- | --- | --- |
| Pick or agree | A | F | J |
| Undo your choice | B | G | K |
| Hold to see defeated teams | Z | Q | O |
| Toggle team stats while holding the guide | X | H | L |
| Browse route while holding | Stick left or right | A / D | Left / Right |
| Next named duo while holding the guide | A | F | J |
| Jump to finale or return to roster | Down / up | S / W | Down / Up |

**Defeated rivals.** Look to the right of the tree. The original trophy stands fill with the fighters you beat. Your latest wins are closest to the tree. Zelda and Sheik share a statue. Gold medallions show the last team. Hold **Z** for the full history. Older builds without the rebuilt engine show a separate gallery to the left.

**Roguelike upgrades.** Hold **Z**, tap **X**, then move left or right to inspect each bonus. Try a Heart, then look again to see which effects would be active in the next fight. Purchases still happen at the shop.

**Team stats.** Hold **Z** in the room, then tap **X** to compare the last fight and your whole Run. The page shows each player’s KOs, damage dealt and fresh damage taken. Fight damage is shown to tenths and excludes starting damage. Carryover uses the whole percentage. Run totals include retries. A revived player returns at 100%, and the line below both cards shows the current plan for the next fight. Tap **X** again to return to the previous roster or map page.

To move again, release Z, let go of the triggers and buttons, and center both sticks. On the couch, both players need to do this. If a stick or button is still held, **Release controls** names the player who needs to let go. The pickup button comes back automatically. The guide hides the field and suppresses local inputs. Players already airborne still land. The scenery's decorative trophies are separate from the actual defeated roster. The game still uses its native round announcements. These controls are provisional.

#### Optional Rest ballot

At Rest, look above the portal for the next team, stage, CPU level and any bonus. The two Heart stations show each teammate’s current damage and what healing would do.

- **Save** by confirming at the gold portal where you arrive.
- **Heal** by tapping right for P1 or left for P2. Confirm with **A**. Both players must choose the same spot. A split vote costs nothing. In Solo, one confirmation decides for the team.
- **Look ahead** by holding **X** on either controller. Hold **H** on keyboard, or **L** for shared-screen P2. Tap left or right to browse. Up jumps to the next fight and down jumps to the finale. Stars mark themed teams and the finale. Pink Hearts mark bonus offers. Release to return to your vote. In a rollback room only your screen changes.
- **Review defeated teams** by holding up on the stick or D-pad. Keyboard players hold **W** or **Up**. Release to return. This view is local to your screen. No one can submit a new vote from behind the list.

Your vote is final for that ballot. If you already confirmed and your partner agrees, the next fight can start while you are looking at the list or the map. The portal stays open when the last Heart is gone.

### Change fighters or start over

At local Classic or Solo results, P1 can press **B** (**G** on keyboard) to return to the main menu in Linux quick play or to character select in a standalone game. If P1 is already ready, press once to undo, release, then press again to leave. In Linux quick play, press **Start** in a local fight and choose **Quit to Home**. In standalone play, quitting during combat with **L + R + A + Start** (P1 keyboard **R + E + F + P**) ends the Run. Release the buttons and press **A** (**F**) on the stopped screen to return to the menu. Standalone play starts a fresh room with the current seed, applied Rules and Solo partner. Pick your fighters again. Progress resets and the next separate launch uses its own settings. In online play both players need a new invitation after a disconnect.

Run `make records` for [local records and milestones](records.md). Confirmed fights count even if you later leave the Run.

## Fight challenges

**High-% Blitz** adds 60% to everyone at the start of the fight, including retries. The native Sanctuary shows your next starting percentage as you heal or undo. In doubles, both players must agree before the numbers appear. You can also check the bottom of the VS screen. Healing to 0% in Sanctuary means you start a Blitz fight at 60%. The bonus doesn’t count toward a damage goal or carry into the next fight.

**True Solo** replaces team objectives with Guard P1, Light Feet, Quick Clear, Sprint and Full Credit. Only final eliminations count for Full Credit. Against multiple rivals, Stay Close gives you ten seconds from the first elimination to the last. Choose **Off** to skip fight goals.

### Doubles challenges

In Classic, look for the gold **+1 HEART** goal in the lobby or at Rest before a challenge fight. See [branching campaigns](#branching-campaigns) for Stay Close, Captain bonuses and the Summit heal. It appears again on the loading screen and stays visible during combat. Both players get the same goal automatically. You can ignore it and win the fight as usual.

Watch the bottom line of the card. It shows seconds left, a KO, or damage gained since the fight began. **P2 +8% / +10%** means P2 can take two more percentage points, even if they started at 80%. Cover Me shows the smaller gain and Double Guard shows the larger. The live estimate can lag a few frames online. The confirmed result at Rest decides the Heart.

| Goal | How to earn the Heart |
| --- | --- |
| Stand Together | Win with both players alive. |
| Guard P1 or Guard P2 | Win with the named teammate alive and at most 25 percentage points above their starting damage. |
| Light Feet | Both survive and gain at most 60 percentage points of damage between them. |
| Quick Clear | Win in 45 seconds or less, including the countdown. The game counts simulation frames, so network waits do not use up time. |

**Teamwork** keeps the same bonus fights. Both of you must survive every goal you want to earn. Stand Together stays in the draw alongside three new goals.

| Teamwork goal | Extra requirement |
| --- | --- |
| Fast Friends | Win in 60 seconds or less, including the countdown. |
| Cover Me | At least one teammate gains 10 percentage points or less. |
| Double Guard | Each teammate gains 40 percentage points or less. |

**Doubles** rewards how you finish the fight. Pick **Goals → Doubles** in local settings or start with `make solo PARTNER=cpu GOALS=doubles SEED=33811`. This Standard route puts the four goals on fights 1, 5, 7 and 10 in the order below. Your CPU partner counts as P2. You need a win, but a contribution still counts if that player falls.

| Doubles goal | How to earn the Heart |
| --- | --- |
| One-Two | Get both opponents out within 10 seconds of each other. The first elimination starts the clock. Even a fall counts. |
| Split KOs | Get one credited enemy KO each. |
| Tag Team | Each teammate deals damage to an opponent. You can both hit the same one. |
| Full Credit | Get credit for both enemy KOs. One teammate can take both. |

Meet two Doubles goals in one Run for **Double Act**. Summit goals count even though they give full recovery. Hold **Z** in the Sanctuary to check your counter on the defeated roster. It also appears in the recap. Spending Hearts keeps your progress. Hold **Z** at fighter select for the [trophy room](records.md#trophy-room).

The card shows progress in gold while you line up a hit or KO. Watch for the countdown after the first elimination in One-Two. KO credit uses the last attacker recorded when an opponent goes out. Starting damage and damage dealt by the other CPU never count as your hits. Online, both games must agree on the result and the underlying hit, KO and timing data before you get a Heart.

Look for **+1 HEART** or **BONUS MISSED** after a goal. Hold **Z** in the Sanctuary for the full result, goal count and defeated teams. Check the player label to see whose damage decided Cover Me or Double Guard. A tie shows **Both**. Times round up to whole seconds. Hold **Z** on the results screen to review each goal, including the damage, time or KO that decided it. A wipe leaves the goal **Open** for a continue. With no continues left, the recap says **Unfinished**. Neither wipe adds a missed goal. A win settles it once, even if you disagree about healing. Clean Sweep is independent of this setting.

Damage goals compare the whole percentages at the start and finish. If P2 starts at 80% on Guard P2, finishing at 105% still earns the Heart. A teammate who returns at 100% after a knockout counts as out for the goal.

With goals enabled, one fight in each group of three before the finale has a challenge. That gives you **2, 4 or 8** chances in Short, Standard or Extended. A Standard Run offers all four types once. A continue retries the same goal. A new Run draws a new set.

You can spend the earned Heart at that very Rest, even if you started the fight with none. A split vote keeps it. A missed goal costs nothing. [Clean Sweep](#optional-clean-sweep) is a separate, optional goal for the whole Run.

**Try it now.** Use `make classic SEED=33811 DIFFICULTY=hard PRACTICE=1` for the scripted opener. Both players ready up. Watch for Stand Together, then check the Heart count before you vote. Use `make native-classic` with the same options for two computers. Remove `PRACTICE=1` to control the fighters.

**Try Captains.** Use `make solo PARTNER=cpu SELECT=native LENGTH=7 DIFFICULTY=hard SEED=1 LINEUP=captains GOALS=doubles FIGHT=3` to practice the third fight. The leader marked **×2** always has the extra stock, even when the rival slots switch on retry. For Full Credit, Split KOs and One-Two, only each rival’s final stock counts. The scoreboard counts all three. Remove `FIGHT=3` to play the whole Run. The finale uses your chosen finale rule.

**Try Themed.** Run `make solo PARTNER=cpu LENGTH=7 DIFFICULTY=easy SEED=33811 LINEUP=themed` to meet Balloon Club on fight 3. Look for the gold stars on the route. Both rivals use the level shown first. A boosted fight shows **LV 3 (was 2)**. The team stays visible during combat, even when a Heart goal is active. Check the defeated roster in the Sanctuary or the Run recap to see the names again. The 7, 13 and 25 fight Runs have 2, 4 and 8 distinct themed teams respectively. A continue gives you the same team again. The usual elite pair is still waiting at the end. Use `make route-preview LENGTH=7 DIFFICULTY=easy SEED=33811 LINEUP=themed` to see the full draw.

**Preview a route.** Run `make challenge-preview SEED=33811` to see the goals without opening the game. You can also specify `LENGTH` and `DIFFICULTY`. Leave out `SEED` to draw a fresh lineup and use the printed seed to host it.

## Play a Run

1. In Classic, [pick and ready](#character-select) on the grid. The two-fight rehearsal uses left or right and one confirmation.
2. Fight as teammates against two CPUs. Everyone starts with one stock and 0% damage. Friendly fire is on. If one player falls, the other can finish the fight.
3. At Rest, compare damage. In Classic leave both choices on Save or agree on a Heart. P1 runs onto the portal to leave. The two-fight rehearsal uses a Save button. Each player commits one vote. Different choices reopen the vote and keep the Heart. Agreeing to heal resets just that player to 0%. A teammate who fell returns at 100% before healing for this playtest.
4. Face a new pair. Follow the Classic rules above. In the two-fight rehearsal, both confirm at the end to retry with the same fighters and one Heart. Close the window to end both processes or to pick new fighters.

| Action | P1 | P2 | Controller |
| --- | --- | --- | --- |
| Move | W A S D | Arrow keys | Left stick |
| Attack or confirm | F | J | A |
| Special or cancel ready | G | K | B |
| Jump | H | L | X or Y |
| Shield | R | U | L or R trigger |
| Grab | T | I | Z or shoulder button |
| C-stick left, right, down, up | 1 2 3 4 | 7 8 9 0 | C-stick or right stick |

The first two detected pads fill P1 and P2, starting with occupied GameCube ports, then SDL gamepads. Keep them plugged in throughout the Run. Keyboard rollover can limit simultaneous keys.

**To test Rest quickly**, use `make practice`. Both players still ready up, vote and retry. Practice locks the fighters, automates both teammates during combat and starts the first two CPUs at 300%. A win is possible, never guaranteed. To try a split vote, press Right for P2, then F and J. After the disagreement press D for P1, then F and J to heal P1.

## Setup

The local prototype uses the [pinned Linux release](arena-check.md#repeat-the-linux-smoke-test), its private [host build](../tools/arena/build.sh), an AVX2 machine with X11 or XWayland and Bubblewrap, plus your own NTSC 1.02 image. On a prepared checkout, set the path for this shell or link your image once as `.local/disc.iso`. Keep it outside Git.

```sh
export MELEE_DISC='/absolute/path/to/disc.iso'
tools/arena/build.sh
make play
```

This is a development build. The build script expects the release extracted into `.local/arena/MeleeUnlocked-1.0.70` and the upstream build dependencies available. If an earlier version of the patch is applied in `.local/upstream`, move that checkout aside before rebuilding. The script can fetch a clean copy at the pinned version.

The [launcher](../tools/arena/play.sh) runs a visible client and a hidden teammate on private loopback. Only input, menu selections and launch coordination use the shared page. Each client submits its own vote over the Arena room link. Only the local window waits for both clients' confirmed frame inputs. The [headless tests](local-transition.md) still exercise rollback.

The disc and game library are mounted read-only. The window can use the local display, graphics devices, audio server and supported controller devices. No Slippi account, live profile or host network setup is required. Logs, replays and temporary settings stay in the printed `.local/arena/play.*` folder. After closing the game you can remove that session folder. Quick play keeps its local settings, registered scores and Career database under `.local/records`. Keep that folder when clearing logs. On an interruption, close and relaunch. There is no mid-Run reconnect.

## Let Mistral test Solo

For a seven-fight Classic attempt with Heart decisions and retries, run `make playtest PLAYTEST_ARGS="--checks campaign --live --record"`. See [Attempt a Classic Run](playtests.md#attempt-a-classic-run) for limits and how to read the result.

For blind goals, repeated attempts and comparisons across builds, see [Find regressions](playtests.md).

On a prepared Linux checkout with the rebuilt private engine, run this from the project root.

```sh
make test-mistral PLAYTEST_ARGS="--record"
```

This opt-in test uses the same private `tailnet-spark/mistral-5-nano` model as the WaW playtests. Each call gets one screenshot of the private game window, the task, up to two previous actions and any requested menu focus. The runner reads the provider from `~/.config/opencode/opencode.json` and sends a single image request directly to its chat endpoint. It starts no OpenCode agent and supplies no tools. The harness keeps game logs, replays and career data local. The model must already be configured for image input. There is no fallback model. Normal `make test` runs offline checks only for this feature.

A fresh Xvfb display, dummy sound and virtual controls keep the test separate from your desktop and saves. Mistral follows a guided path through Solo, fighter select, an outfit change and Fight Rules. It can flag a blocked screen, choose the color direction, apply or cancel Rules, read the returning P1 color and call attacks. The runner takes a combat screenshot, then pauses while Mistral picks its first attack. Mistral chooses an attack and reads the two damage meters at the bottom of the screen. An unreadable meter can be reported as unknown. Between replies a local controller follows the other fighter, jumps toward platforms, turns back near ledges and attempts to recover with drift, a remaining jump or an up-special. The isolated Solo opener and campaign read paired fighter positions from the local replay stream. The runner sends Mistral the screenshot and task, keeping the coordinates local. It discards updates more than 12 seconds old or received after the fight ends. This checks one opening fight. It does not measure human reaction time or controller feel.

- To add an observation prompt after a fighter is picked, use `make test-mistral PLAYTEST_ARGS="--focus 'Check whether the P1 portrait matches the preview' --record"`. The route stays the same.
- To rehearse without any model calls, use `make test-mistral PLAYTEST_ARGS=--scripted`.
- The default budget is 10 requests including retries and 210 seconds. Set `--max-decisions` or `--max-seconds` inside PLAYTEST_ARGS. Allow at least seven decisions for the menus and first attack. The controller can finish the fight with the last pattern when the request budget runs out.

Open the printed folder under `.local/mistral/`. It holds numbered screenshots, `decisions.jsonl`, live request timings in `inference.jsonl`, `inputs.jsonl`, `report.json`, both private recordings under `arena/` and, with `--record`, a silent `gameplay.mp4`. Recording needs FFmpeg with X11 capture and H.264. The runner also uses ImageMagick, Python Xlib and the prepared launcher environment.

A loss can pass. The check requires a completed fight, the expected fighter and outfit on both seats, matching states and inputs, and a recorded P1 attack command. A model observation is a review note. Verify it against the frame before filing a bug. A blocked or incomplete test exits nonzero.

## Verify the window

From the prepared repo root, install or provide Xvfb with `xvfb-run`, Xauth, Python Xlib and a software OpenGL driver for these optional tests.

```sh
python3 tools/arena_window.py play
python3 tools/arena_window.py practice
```

Each window test starts a separate virtual display with no physical input devices. Audio goes to a dummy device or a private recording. The first changes P2's fighter, readies each player and sends opposite movement keys during a normal match. It checks both replays for distinct concurrent movement, matching states and unassisted starting damage. The second drives a split vote, agrees on Heal P1, checks both fights with the [duo checker](../tools/arena_replay.py), retries and checks the fresh opener. Both close the window and wait for the pair to exit. Software rendering can be slow. A timeout or an unexpected result leaves the session unverified.

Run `make test-classic-presets` for Classic and `make test-journey-presets` for Adventure and Roguelike. These offline checks exercise 27,216 settings per mode through both invitation formats and the route preview. They use one seed per combination and play no matches.

These optional checks use separate virtual displays and scripted inputs. Add `COOP_CAPTURE=1` for screenshots. The desktop checks, `early-forge` and `COOP_TEST_LIVE_RUN=1` use ordinary opponents starting at 0%. The remaining rows in this table use Practice with 300% enemy starts. Both kinds of full campaign check compare the two recordings through the last fight and verify the next Run starts fresh.

The full Solo check launches `make solo PARTNER=cpu MODE=roguelike ROUTE=boss FINALE=elite` or its Adventure equivalent. It presses keys on P1’s private display, checks for movement and C-stick attacks in the recordings and plays alongside the level 7 CPU. The team carries its actual damage between fights. It can lose, continue and still fail to finish within the test limit. This checks the software, leaving controller feel and timing for a human playtest.

| Command | Check |
| --- | --- |
| `COOP_TEST_DESKTOP=1 COOP_TEST_DESKTOP_BACK=1 COOP_TEST_MODE=roguelike COOP_TEST_FULLSCREEN=1 COOP_TEST_KEEP_RULES=1 python3 tools/arena_window.py reselect` | Return from both rosters, then play Solo and check the settings after a quit. |
| `COOP_TEST_DESKTOP=1 COOP_TEST_DESKTOP_BACK=1 COOP_TEST_MODE=adventure COOP_TEST_PLAYER_ROUTE=1 python3 tools/arena_window.py play` | Return twice, then use both keyboard seats for the Adventure opener, Trial and Sanctuary. |
| `COOP_TEST_DESKTOP=1 COOP_TEST_MODE=roguelike COOP_TEST_PARTNER_HEART=1 COOP_TEST_FULLSCREEN=1 python3 tools/arena_window.py reselect` | Heal P1 in Solo, undo, walk to P2’s Heart and verify both players’ damage in fight two. Includes Shared Heart if the opener earns five coins. |
| `COOP_TEST_DESKTOP=1 COOP_TEST_MODE=adventure COOP_TEST_PARTNER_HEART=1 COOP_TEST_DESKTOP_BACK=1 python3 tools/arena_window.py play` | Switch to P2’s Heart on the couch. P2 agrees from the tree. Check both recordings of the Trial. |
| `python3 tools/arena_window.py early-forge` | Use ordinary Solo controls on seed 1, choose Coin Charm after the first win, keep the three coins, heal, undo and check the next fight. |
| `COOP_TEST_JOURNEY=roguelike COOP_TEST_LIVE_RUN=1 COOP_TEST_ELITE=1 python3 tools/arena_window.py boss-solo` | Play seven fights with ordinary controls and check a fresh wallet. Add `COOP_TEST_FORGE=bell` to take Rescue Bell instead of Coin Charm. |
| `COOP_TEST_JOURNEY=adventure COOP_TEST_LIVE_RUN=1 COOP_TEST_ELITE=1 python3 tools/arena_window.py boss-solo` | Take Springs and fight a Captain, check healing in the next fight and reach the next seed’s first choice. |
| `COOP_TEST_JOURNEY=roguelike COOP_TEST_FORGE=bell COOP_TEST_ELITE=1 python3 tools/arena_window.py boss-easy` | Disagree on the Forge gift, pick Rescue Bell together and check each bounty and recovery against both replays. |
| `COOP_TEST_JOURNEY=adventure python3 tools/arena_window.py standard` | Play 13 fights and check all three right-hand rewards with goals off. |
| `COOP_TEST_JOURNEY=roguelike python3 tools/arena_window.py extended` | Play 25 fights, acquire six regular upgrades and a Forge upgrade and check Seed payouts. |
| `COOP_TEST_JOURNEY=roguelike COOP_TEST_ELITE=1 COOP_TEST_POOR=1 COOP_TEST_AUDIO=1 python3 tools/arena_window.py boss-easy` | Check one rejection tone per player and press, then keep two coins at the shop before fight four. |
| `COOP_TEST_JOURNEY=roguelike COOP_TEST_LAST_SHOP=1 python3 tools/arena_window.py boss-easy` | Spend both Hearts on seed 3, split a purchase, buy the last Spare Heart and check the restart at seed 4. |

Add `COOP_TEST_MENU_RELEASE=1` to a desktop test to hold a direction when closing the map. Check that one player cannot pick or lift a coin while the other is still holding the stick. With `COOP_TEST_DESKTOP_BACK=1`, this checks the grid too.

Add `COOP_TEST_MENU_RELEASE=1` to a `COOP_TEST_JOURNEY` run to hold Confirm across the first fork, the first shop or event and the Run recap. Use `COOP_CAPTURE=1` for images before and after release. The short Wine check covers the first fork and stop on each display, then verifies the chosen fight. The [full Wine checks](native.md#play-both-branching-campaigns-through-the-finale) follow both recordings through the first Boss Duo result.

Use these focused checks when changing Classic. All run on private displays. Add `COOP_TEST_SCOUT=1 COOP_CAPTURE=1` to a Classic setup or Practice check to inspect the opener, third fight, finale and return to fighter select. The Themed setup, full Run and native milestone checks also exercise the named team shortcut. The local `full`, `standard`, `extended` and `milestone` checks use isolated Practice with 300% CPU starts throughout and never count toward records.

| Command | Check |
| --- | --- |
| `COOP_TEST_CLASSIC=1 COOP_TEST_AIR_PICKUP=1 SANCTUARY=walk python3 tools/arena_window.py practice` | Jump and take a Heart. Check both recordings for a pickup without an aerial attack, undo without a special and one confirmed heal. |
| `python3 tools/arena_window.py audio` | Leave Easy Solo idle through automatic menu navigation. Check for music with no game effects, then confirm and check the fight effects. This uses SDL disk output on the private display. |
| `python3 tools/arena_window.py setup` | Select a Solo partner and custom rules. Check the first fight in both recordings. |
| `COOP_TEST_SWITCH=1 SANCTUARY=walk COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 python3 tools/arena_window.py setup` | Switch from practice to a 13-fight Run, then clear the opener and go through the Sanctuary. |
| `COOP_TEST_SWITCH=1 SELECT=doubles COOP_TEST_ROSTER_RULES=1 python3 tools/arena_window.py fight-couch` | Switch from a full Run to fight 10 on the Melee roster and retry together. Check both replays and no credit. |
| `COOP_TEST_CLASSIC=1 COOP_TEST_TEAMWORK=1 python3 tools/arena_window.py practice` | Earn Fast Friends, disagree on healing, spend the bonus and continue after a wipe. |
| `COOP_TEST_CLASSIC=1 COOP_TEST_DEFAULT_ROOM=1 python3 tools/arena_window.py practice` | Launch Classic with no room override and walk through the portal. |
| `SANCTUARY=walk COOP_TEST_CLASSIC=1 COOP_TEST_WALK_SPLIT=1 tools/native/wine.sh native` | On the prepared Linux test host, verify a split, retry and heal with the Windows kit under Wine on isolated loopback. |
| `COOP_TEST_SWEEP=skip SANCTUARY=walk COOP_TEST_CLASSIC=1 COOP_TEST_TEAMWORK=1 tools/native/wine.sh native` | Ready without joining Clean Sweep, earn a Teamwork Heart and leave Rest. |
| `COOP_TEST_SWEEP=1 COOP_TEST_GOAL_RETRY=1 COOP_TEST_CLASSIC=1 COOP_TEST_RULES=1 tools/native/wine.sh native-live` | Withdraw the host request, join the guest request and retry an open goal. Check both players’ live inputs, timers, signatures and Heart balances. |
| `COOP_CAPTURE=1 COOP_TEST_STATS=1 SANCTUARY=walk COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 python3 tools/arena_window.py setup` | Check Solo team stats from both the roster and map, the pending heal, and the portal. |
| `COOP_CAPTURE=1 COOP_TEST_COUCH_GUIDE=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_AUDIO=1 python3 tools/arena_window.py practice` | Open the roster, route and stats as each couch player. Check who needs to release controls on both screen sizes. Check both replays for stray attacks or shields, then pick up and undo a Heart. |
| `COOP_CAPTURE=1 COOP_TEST_NATIVE_REMATCH=1 tools/native/wine.sh native` | Extend the paired rehearsal below. The guest checks team stats after fight 2 and the host after fight 5. Confirming inside the guest recap must leave P1 waiting. Add `COOP_TEST_MENU_RELEASE=1` to hold Confirm as the recap closes on each machine. Take one shared continue after a Boss Duo loss. Recheck both sets of recordings with `python3 tools/native_run.py --rematch PATH`. A first-try win cannot prove the retry. |
| `COOP_TEST_NATIVE_RUN=1 tools/native/wine.sh native` | Try the full Short Easy Boss Duo route with the Windows guest. Only fight one starts assisted. The script saves once, then heals P1 when hurt. It allows up to three retries before the finale and checks either final outcome. Recheck completed recordings with `python3 tools/native_run.py PATH`. |
| `COOP_TEST_MILESTONE=1 tools/native/wine.sh native` | Invite the Windows kit under Wine. P2 jumps past the portal and waits for P1. Save, then heal P1 at the next stop and face Balloon Club. Only the opener has assisted CPU damage. Recheck the five recordings per side and three fight codes with `python3 tools/native_run.py --milestone PATH`. |
| `SELECT=doubles SANCTUARY=menu COOP_VIRTUAL=1 COOP_CHECK_COMMANDS=1 COOP_TEST_CLASSIC=1 COOP_TEST_ADAPTIVE=1 COOP_TEST_BATTLE_INPUTS=1 tools/native/wine.sh native-live` | Use separate player inputs in the native selectors, then move and attack against trained rivals. Compare both recordings and the exported Windows report. |
| `COOP_VIRTUAL=1 COOP_CHECK_COMMANDS=1 COOP_TEST_PLUS=544 COOP_TEST_HEAL_UNDO=1 COOP_TEST_ADAPTIVE=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk tools/native/wine.sh native` | Start with regular Kirby and Mewtwo at 300%. Check the playable room, agreement and undo. Verify both sets of controls when Pro Sheik and Luigi enter at 0% after the portal. |
| `COOP_VIRTUAL=1 COOP_CHECK_COMMANDS=1 COOP_TEST_PLUS=112 COOP_TEST_ADAPTIVE=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk tools/native/wine.sh native` | Install the checked Plus folder in a fresh guest. Check time corrections, Pro Luigi and Sheik on Battlefield, a Heart offer and undo, then Pro Yoshi alongside a CPU. Scripted Practice starts the first rivals at 300%. |
| `COOP_VIRTUAL=1 COOP_CHECK_COMMANDS=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_ADAPTIVE=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk tools/native/wine.sh native` | Check the four-model guest against Fox and Falco. Undo an agreed heal and compare the restored damage with the first recording, then enter an ordinary CPU fight. |
| `COOP_TEST_PRO_FORK=trial python3 tools/arena_window.py solo` | With the Plus pack, fight through the Adventure opener on seed 1092. Verify the Trial choice, a heal and undo, the portal, both models and the trained partner. Use `COOP_TEST_PRO_FORK=spring` to check recovery and a mixed team instead. |
| `python3 tools/arena_window.py pro-solo` | Play the seven-fight First route with Adaptive rivals and a Pro partner using virtual controls, normal damage and real continues. Check both replays and the final results. |
| `COOP_TEST_PLUS=112 COOP_TEST_ADAPTIVE=1 COOP_TEST_BATTLE_INPUTS=1 python3 tools/arena_window.py fight-solo` | Practice twice against Luigi and Sheik with a trained Luigi on the grid. Add `SELECT=doubles` for a trained Sheik on the native roster. |
| `COOP_TEST_PLUS=1055 COOP_TEST_BATTLE_INPUTS=1 python3 tools/arena_window.py fight-couch` | Start two Pro+ fights on Yoshi’s Story with the rival controllers on opposite clients from seed 112. |
| `COOP_TEST_AUDIO=1 COOP_CAPTURE=1 python3 tools/arena_window.py full` | Run seven fights with six playable rooms. Check both replays, carryover, scores, music at the room reveal and the recorded mix from each portal to the next fight. Save 16:9 and 4:3 title captures. |
| `COOP_TEST_SCOUT=1 COOP_CAPTURE=1 COOP_TEST_SWEEP=1 python3 tools/arena_window.py standard` | Enable Clean Sweep, then play 13 Normal fights with four named duos and live goals. Check all 26 opponents across both recordings, twelve portals, payouts, retries and both recap pages. |
| `COOP_TEST_SCOUT=1 COOP_CAPTURE=1 python3 tools/arena_window.py extended` | Check the 25-fight Easy route, including a fresh draw after fight 13, eight named teams, the combined goal on fight 21 and all four recap pages. |
| `COOP_CAPTURE=1 python3 tools/arena_window.py boss-solo` | Run the same Easy rehearsal with Solo’s level 7 CPU teammate and scripted P1. Check all six portals, the four-stock ending, the recap and the next seed. Practice starts opponents at 300% and awards no career credit. |
| `COOP_CAPTURE=1 python3 tools/arena_window.py boss-easy` | Attempt a Boss Duo clear in Short Easy Practice with Vanilla AI. All rival openers start at 300%. Check both screen widths, then verify P1 waits for P2 to start a fresh Run. The test fails if both players keep losing after five retries. Use `python3 tools/full_classic.py --stopped PATH_TO_TEST` to verify a stopped loss separately. |
| `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py boss` | Check both enemy stock counts on a full seven-fight Boss Duo Practice through six portals, including the seeded finale retry. |
| `COOP_TEST_GALLERY=1 COOP_CAPTURE=1 python3 tools/arena_window.py doubles` | Preview the nine trophies, then check Double Act and all four Doubles goals in Standard Practice. See the [Solo and Windows checks](arena-check.md#check-doubles-goals-in-isolation). |
| `python3 tools/full_classic.py PATH_TO_TEST` | Recheck the saved `extended`, `standard`, `doubles`, `boss`, `boss-easy`, `boss-solo` or `full` recordings offline. Check both finale stock reports when present. Use the directory printed after “Local co-op logs”. |
| `COOP_CAPTURE=1 python3 tools/arena_window.py milestone` | Inspect seed 1 before and during fight three at 16:9 and 4:3. Undo a heal at 0%, then check Across Time and Quick Clear together during play, the extra Heart, the defeated roster and both replays. |
| `COOP_CAPTURE=1 python3 tools/arena_window.py clear` | Use an isolated assisted finale, check victory and the recap, then confirm a fresh seed on both seats. |
| `python3 tools/arena_window.py encore` | Jump to the final fight in a disposable rehearsal. Check both recordings for the extra stock before and after a continue. No earlier wins are credited. |

For an additional controller check run `make test-pads` with the pinned checkout, pkg-config and SDL2 development headers installed. It uses virtual controllers in a separate Bubblewrap namespace, sends different stick and button inputs and detaches P1. Only P2 should continue to move.

## App launcher

### Linux quick play

The Linux game renders at 3× internal resolution for sharp text and fights on a 1440p display. To reduce GPU load for one session, launch with `COOP_RENDER_SCALE=2 tools/desktop/launch`. Use `1` for the original resolution. Window size and fullscreen are independent of this setting.

Open **The Last Heart** on a prepared Linux desktop with X11 or XWayland. Pick **Solo** or **Couch Co-op**. On the private build the game draws this menu. The game stays open through fighter select, the fight and the results. Press **B** (**G**) at results before readying to return to the main menu. Solo, Couch Co-op, Practice and private Online Co-op share one game process and window. The engine opens fighter select directly behind Home.

- On the rebuilt game, highlight **Solo** or **Couch Co-op** and press **A** (**F** or **Enter**) or **Start** (**P**) to choose fighters. The default is a 13-fight All-Star Run on Normal.
- Returning home puts the cursor on the section you left. Quick menu options stay set until you close the window. Changes made later on the fighter roster apply only to that Run. Press **B** (**G**) on the main menu to quit.
- On the roster, press **Y** for **Fight Rules**. Change the campaign, length, **Difficulty** and Solo **Partner** on the first page. Press **R** (**2**) for **Team & Options**. Choose a partner fighter and level there, or adjust **Scaling** when **Partner** is **Off**. Press **A** (**F**) to apply or **B** (**G**) to cancel. **More Options** on Home keeps defaults for items, team attack, launch ratio and special fights. The fallback desktop menu still offers a setup screen before fighter select.
- Move the hand with the stick (**WASD**), cycle outfits with the C-stick (**1 / 2**), place your coin with **A** (**F**) and press **Start** (**P**) to fight. To leave, lift the coin with **B** (**G**), release, then hold **B**. In Couch, clear both picks first.
- Choose **More Options → Run Library & Settings** for custom Solo and Couch Runs. Choose **Presets** for the daily challenge or a ready-made Run. To keep the current setup, press **B** from Custom Run and save it in **Favorites**. A filled slot asks before replacing or deleting it.
- In **Run Codes**, **Share Current Run** fixes a random seed so you can play the same route. To load one, choose **Enter Run Code**. Press **Y** to paste or select each character with **A**. Use **X** to erase and **Start** (**P**) to check the code. Review the setup before choosing fighters.
- **Career & Practice → Career** shows local records, medals, recent Runs and Sanctuary skies. On **Recent Runs**, press **A** or **Enter** to browse up to ten Runs. Open a Run for the recorded fighter stats. **Replay Seed** starts from fight 1. Co-op records replay on the couch. For All-Star and Doubles, highlight **Practice Fight**, choose a number with left or right and press **A** to practice without career credit. On the skies page, press **A** or **Enter** to cycle through unlocked skies. The selection is saved immediately.
- During a local fight press **Start** (**P**) to pause. Choose **Review Run** to see progress, team KOs, goals and seed. **Audio & Display** works here too. Either teammate can resume. **Restart Run** returns to fighter select with the original setup and seed. This resets progress, including changes made on the roster. **Quit to Home** ends the Run. Both actions ask first.
- If a controller drops during a local fight, the game requests a pause. Reconnect the controller or use the keyboard and choose **Resume**. A private online fight keeps running while you reconnect.
- In **Settings**, fullscreen, volume and **Menu & Run Sounds** apply immediately. Turning off the cues leaves combat audio alone. Heavy AI and LAN are saved for new sessions. From Home, **More Options** opens with **Run Library & Settings** selected. Press **A** (**F**) to open it. For Direct connections or game file setup, press **X** for **Direct & Setup** on the **More Options** screen. The desktop fallback opens it directly.
- At a Roguelike decision, hold **Z** (**Q** for P1 or **O** for P2) and move the C-stick left or right (**1 / 2** or **7 / 8**) to inspect upgrades. In Sanctuary, hold **Z** and press **X** (**H** or **L**) for team stats. Release **Z** to resume.

In combat, the upper left shows Hearts, progress and remaining rival stocks when applicable. The upper right tracks your goal. In Sanctuary, look for the next rivals on the stage displays. Break all five targets before time runs out to earn one shared Heart. The exit lights up when both players agree. On the results screen hold **Z** (**Q** for P1 or **O** for P2) for the recap. Both human players confirm a retry or a new Run.

The Linux game uses the system Python runtime (including `libpython3.so`) for local saves and the Run Library. To build continuous quick play on a prepared glibc Linux checkout, run `make engine-rooms` and `make shortcut`. To check both seats on a private display, run `COOP_GAME_MENU=1 COOP_TEST_CONTINUOUS=1 make test-home-window`. Set `COOP_CONTINUOUS=0` to use the previous process layout. Without the matching embedded host or an X display, the desktop entry opens the full launcher. Use `tools/desktop/launch --launcher` to open it directly.

### Online Co-op on Linux

1. Open **Online Co-op**. Both players need matching campaign builds and their own game files.
2. The host chooses **Create Room**, picks a mode, length and difficulty, then creates the room. Press **Y** before creating a room to adjust the rules. Share just the four-character code privately.
3. The guest chooses **Join Room**. Use the stick or D-pad and **A** to pick letters and numbers, or type the code. **B** or **Backspace** erases one character. After entering all four, press **A** or **Enter** to join.
4. Check the agreed campaign, then each press **A** or **Enter** to ready up. Press again to cancel while waiting. When both players are ready the roster opens in the same game. Keep using the controller you used in the menu.
5. From character select, lift your coin and release **B**, then hold **B** (**G**) to return both players to the room. Ready up again to play another Run. To disconnect from the lobby, use **B** (**Escape**).

If a join fails, read the message beneath the code. Press **A** to retry the same code or erase the last character to correct it. After a connection closes, the host can create a fresh room with the previous settings. A code that has already connected two players is spent.

Both players can also connect through the full launcher. Choose it for advanced room settings or Direct codes. To rehearse the native menu privately on a prepared development checkout, use `COOP_GAME_MENU=1 make test-home-online`. Omit the flag to check the desktop fallback. It starts two virtual displays and a loopback room server with disposable profiles.

### Full launcher

Close Dolphin and open **The Last Heart**. On Linux, `make shortcut` prepares the launcher environment and installs the menu entry. A second click while the launcher or its game is open leaves that session alone. Select your clean Melee NTSC 1.02 ISO under **Setup → Game & AI**. This tab also shows game files, Pro AI+ and RL Bosses. Find fullscreen, volume, room settings and controller tests under **Online & Audio**.

Choose **Solo Run** or **Couch Co-op**, then **Start Run**. For online play, one player chooses **Create Room** and shares the code privately. The other chooses **Join Room** and enters the four characters. Both choose **Ready Up**. On Windows, use `Last-Heart.cmd` from the matching extracted kit. If the room server is unavailable, use **Direct codes** to exchange the HOST and JOIN codes privately. Both methods need a direct connection between players.

Use a browser-recognized gamepad or the keyboard. Release the buttons and center the stick when the screen changes. The browser may need an initial button press to recognize the pad. For a compatible Nintendo adapter, try **Setup → Online & Audio → Connect GC Adapter**. The launcher releases the adapter before starting or readying up. Reconnect in Setup after play for menu control.

- Move with the stick, D-pad or arrow keys. **A** or **Enter** confirms. **B** or **Escape** goes back.
- Choose **Mode**, **Length** or **Difficulty** in the lobby. **Y** opens **Rules**. Move up or down for an explanation and left or right to change the value. **L/R** turns pages inside Rules, Extras, Setup and Career. In dialogs, **Page Up/Page Down** also changes tabs. Choose **Partner** or **Enemy Scaling** under **Rules → Match**. Online, the host edits and the guest reviews.
- **Start** launches a local Run or toggles Ready online. Both players must be ready. **Return to Lobby** ends the current game for both players and keeps the room open. **Disconnect** leaves the room.

Open **Extras** for presets, favorites, run codes and local Classic practice. Open **Career** to review nine medals, check the Clear Wall or choose **View Run Card** for the latest [Team Stats and highlights](records.md#team-stats-and-run-cards). In **Skies & History**, preview a recent Run, choose **Copy Run Card** or load its seed. Clear Elite, Encore and Boss Duo across any campaigns to unlock the **Meteor Shower** sky.

### Doubles Pro AI

Under **Rules → Battles**, choose Dynamic, Scaling or Full-Speed Pro AI. **Pro Speed** sets reaction delay for rivals. As levels rise, Dynamic and Scaling go from 26f to 22f on **Chill**, 22f to 18f on **Standard** or 20f to 18f on **Fast**. Fewer frames mean faster reactions. Full-Speed uses the faster end from fight one, except during Enrage. Falcon and certain Fox and Marth models add three frames. [See the full table](pro-ai.md#trained-opponents).

In **Setup → Game & AI**, install **RL Bosses Core** for 19 matchups. **RL Bosses+** adds 36 policies (827 MB) for 43 total matchups. Under **Rules → Battles → RL Bosses**, **Bosses Only** covers trained Captains, finalists and enraged rivals. **All Eligible** includes regular Pro fights. **Off** keeps regular models. Uncovered matchups also keep their regular models.

Choose **Run AI Speed Test** for a local measurement. **Heavy RL Models → Auto** requires a Safe result with Core installed, under 10 ms average and 14 ms p95. That means 95% of measured steps finished within the reported p95 time. On Caution, leave Auto selected or choose Off. On allows heavy models even after Caution. Online, the game uses the highest pack both players share and both must allow heavy models.

### Launcher updates

From Home, open **Setup → Updates & Tools**. Paste a trusted release URL and choose **Check for Updates** to save it. Review the version and notes, choose **Install Update**, then close and reopen the launcher. If friends see a build mismatch, both should install the same release. Linux source changes to the game still require a matching native build.

The launcher reads `LAST_HEART_UPDATE_URL` until you save an `update_url` preference. Use HTTPS for a GitHub Releases API endpoint ending in `/releases/latest` or a JSON mirror. HTTP works on localhost for testing. Only use a publisher you trust. The publisher supplies both the package and its checksum.

A mirror can serve a stable version and a ZIP with a relative or absolute URL. Supply the actual 64-digit hexadecimal SHA-256 in place of the placeholder.

```json
{"version":"4.2.0","notes":"Native menus and Sanctuary","assets":[{"name":"Last-Heart-Linux.zip","url":"kit.zip","sha256":"<sha256>"}]}
```

Provide one matching ZIP per platform, or a single generic ZIP. GitHub releases can use an asset digest or a companion `SHA256SUMS` file. Use paths relative to the install directory, including the normal `App/` folder for Windows kits. Updates leave `.local/` in place. Locked files can require closing other instances or extracting a fresh kit.

### SDL menu

If your browser cannot see the GameCube adapter, use the shortcut’s **Open SDL menu** action or run `tools/desktop/launch --sdl`. Check the upper right for your GameCube port or **Controller** for a regular gamepad.

1. Use **↑ / ↓** to pick **Solo + CPU** or **Couch co-op**.
2. Press **Z** on GameCube or keyboard, or the **right shoulder** on an SDL gamepad, to cycle Classic, Adventure and Roguelike. You can also click the campaign name.
3. Use **← / →** to choose a [route](#featured-routes). **Shuffle** starts a shuffled 13-fight Run. One step right picks **First run**, seven Easy fights. Two steps from Shuffle picks **Boss Duo**. In Adventure and Roguelike, try the right path before fight four on this route to face a Captain.
4. Keep the [Melee Doubles roster](#native-team-select) or press **Y** to use **Fast Grid**.
5. Press **X** or **F11** for fullscreen. Press it again to go back to a window. **A** or **Start** launches the game. **B** closes the menu.

**Change campaigns.** At character select in the app, use **B** to clear any picks. On the couch both fighters must be unpicked. Release, then P1 holds **B** for a moment (**G** on keyboard). The bar fills and the menu returns. In Linux quick play you can choose another mode immediately. In the full launcher you see your last choices. Press **Z** to change campaign or **B** to close. Starting from here uses the selected preset again. A shuffled route gets a fresh seed. Returning to character select after quitting a fight keeps the settings you applied.

Fullscreen carries into the game and stays on if you quit a fight to pick another fighter. The next time you open the shortcut it starts windowed. From a terminal, use `make solo ROUTE=first COOP_FULLSCREEN=1` or `make classic ROUTE=first COOP_FULLSCREEN=1` for local fullscreen play.

On keyboard use the arrows, **Y**, **Enter** and **Esc**. With a mouse, set the campaign, route and roster first, then click Solo or Couch to launch. **Rehearsal** opens the original two-fight room. The shortcut’s **Practice** action still starts scripted Heart practice in desktops that show actions.

Run `make shortcut` to rebuild and install after moving the checkout. Building the menu uses the prepared port checkout, a C++17 compiler, pkg-config, SDL2, librsvg and libusb. Remove `last-heart-coop.desktop` from your user applications directory to uninstall the shortcut.

## Route and results

The two stops are Dream Land followed by Yoshi's Story. The highlighted stop shows your next CPU pair while the game prepares the fight. Rest previews the next pair beside the vote instructions.

The end screen sums the whole Run. KOs use the last recorded attacker when a CPU loses a stock. **Rival stocks lost** counts every enemy stock lost. A self-destruct or CPU friendly fire can put that number above the two players' combined KOs. Dealt measures positive changes in opponent damage credited to that player. Taken includes all increases on that player's main fighter, including friendly fire. These are replay-based estimates. A lingering last-hit credit can count a later fall. Starting damage, the practice handicap and companion fighters are excluded. Totals are rounded once for display. A continue keeps the Run totals. Starting a new Run resets them.

## Optional Clean Sweep

Before you ready up, press **X** on a controller or **H** on your own computer. On one shared keyboard P1 uses **H** and P2 uses **L**. Tap again to withdraw. In Solo, P1 decides.

**Request sent** means your partner can still join. Wait for **Clean Sweep ON** if you want to try it together. Ready up without joining to skip it. Either way, the team can still earn Hearts from fight goals.

Finish every fight with both teammates still standing. A knockout misses the goal even if the other player wins. Keep playing, heal and win the Run as usual. A continue keeps a missed goal. A fresh Run resets its progress. Hold **Z** in the Sanctuary or check the Run recap for Clean Sweep progress. After a KO, the first missed fight stays visible even if you continue. Clean Sweep earns recognition at the end of a Run and awards no extra Heart.

## Host and guest rehearsal

Use `make pair-practice` for a private, same-machine rehearsal with two game windows. One hosts, one joins. Each screen labels your seat and mirrors the other player's fighter, optional challenge, ready state and vote. Focus each window in turn. Both use A/D to choose, H for Clean Sweep and F to lock. Ready is final here. Closing either window ends the pair.

- From each window press H then F. Watch the scripted opener.
- At Rest leave the host on Save, move the guest one step right to Heal P1 and confirm separately. Wait for a new ballot. Move the host right and confirm in both windows. Compare the starting damage.
- Confirm in both windows after the result. The first CPU team should return in the same room.

`make pair` uses manual combat and the P1 keyboard layout in each focused window. These modes are for testing separate clients. The keyboard follows focus, so use `make play` for simultaneous couch play. The guest audio is muted. Separate windows use their own input memory. Arena carries the selections, readiness and committed votes. Loopback stays isolated. Neither mode connects across computers.

Run `python3 tools/arena_window.py pair-practice` to automate this check on Xvfb. Add `--link regional` to apply [delay, jitter and loss](local-transition.md#simulated-network) inside the disposable namespace. This test compares both replays, scores and the fresh opener, then verifies the measured link for all three matches. The separate windows predict remote input during combat. Each waits for a matching post-rollback game report from the other before committing a result. The network test requires recorded rollback corrections and zero reported desyncs. The one-window couch and streaming modes still wait for both inputs.

## Play with a remote guest

Run `make remote` to stream this campaign to a Windows browser. See the [guest kit and pairing steps](remote.md). Use `make remote-practice` to try the Heart vote together with scripted fights.

## Prepare a friend test

For a Windows friend, start with [the private Arena guide](friend.md). Run `make arena-online-check` on the prepared Linux checkout to verify your disc and downloaded archive and extract a separate stock copy under `.local/online/` on first use. It checks the archive each time and reuses the existing installation. Leave it on 1.0.70.

Close Dolphin and run `make arena-online` to launch that copy. This is an ordinary networked game with access to your Slippi sign-in, controller and network. It keeps its own settings and replays. Only pair privately. The local campaign stays isolated and uses its original release. Two real computers still need to test this pairing.

Run `make friend-kit` to build `dist/last-heart-check.zip`. It contains [a guide](friend.md) and two Python files. It checks the stock two-machine Arena baseline and compares replay fingerprints. No campaign binary, game files, machine settings, profiles, room codes or recordings are included. Each player supplies their own disc image and release. The check is offline and reports only local results.

### Run recap

Hold **Z** on a Classic result to review your Run. Use **Q** on keyboard, or **O** for shared-screen P2. Use left or right to browse seven fights at a time. Up goes to the first page and down goes to the latest.

Each row shows the opponents, the result, how many tries it took, the goal and who healed. A lost attempt keeps a goal open for a possible continue. The totals count settled goals and Hearts actually spent. Release and center the stick before choosing a continue or a new Run. You can retry without opening the recap.
