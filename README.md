# Melee All-Star Co-op

Take on the roster alone or with a friend. Damage carries between fights, and Hearts are scarce.

## Choose a campaign in v4.2.0

On a prepared Linux desktop, open **The Last Heart** and choose **Solo** or **Couch Co-op** with **A** or **Start**. At fighter select, press **Y** for rules. Flick the C-stick left or right (**1 / 2**) to change your Solo outfit or the team color when playing with a partner.

To play online, choose **Online Co-op**. One player creates a private room, the other enters its four-character code, and both choose **Ready Up**.

**Career & Practice** holds records, trophies and practice fights. **More Options** has defaults and the Run Library. Press **X** there for Direct and game file setup. Windows opens the full launcher directly. See [launcher controls](docs/play.md#app-launcher).

**Solo** starts in **True Solo · Pure 1v1**. Face Pro AI and RL Bosses one at a time. At fighter select, press **Y** for **Rules**. The first page has **Difficulty** and **Partner**. Set **Partner** to **CPU** or **Pro** for doubles, or leave it **Off** and switch **Scaling** to **Outnumbered** in **Team & Options** for 1v1 → 1v2 → 1v3. The terminal equivalents are `PARTNER=none|cpu|pro` and `SOLO_SCALING=1v1|outnumbered`.

- **Classic** includes All-Star (the default) and Doubles. Pick when to spend your Hearts on a fixed route. To practice a two-stock Captain, try `make solo ROUTE=first LINEUP=captains FIGHT=3`.
- **Adventure** lets you take a heal or a Heart now, or risk a tougher fight for more Hearts or a full team heal. Try `make solo MODE=adventure ROUTE=first`.
- **Roguelike** offers 21 upgrades in True Solo and 24 in doubles, including four Cursed Relics. Keep goals on to unlock all nine synergies. Use `make solo MODE=roguelike ROUTE=first SEED=1` and go right after one win to try the Star Forge.
- **Boss Rush** skips straight to elite rivals. Beat Captains and the final boss over seven fights to earn Boss Slayer. Try `make solo MODE=bossrush AI=dynamic`.

In **Career**, check four campaigns and nine medals. True Solo saves a 1P Run Card with an `LHRUN.4` code for Solo Run. Select **View Run Card** to share your [Team Stats, highlights and build](docs/records.md#team-stats-and-run-cards).

For two players on one screen, replace `solo` with `classic`. Download the [player guide](https://github.com/AustinKelsay/melee-all-star-coop/releases/latest/download/The_Last_Heart_Player_Guide.pdf) or read about [voting, upgrades and retries](docs/play.md#branching-campaigns).

## Doubles Pro AI

Choose **Rules → Battles** to set Pro Speed and decide when RL Bosses appear. In **Setup → Game & AI**, install Core, add RL Bosses+ for 43 total matchups and run the AI Speed Test. Auto enables heavy models after a Safe result.

In Solo, set **Rules → Match → Partner** to **Pro**. Tap the D-pad after Go to direct your teammate. **Left** splits targets, **Right** focuses on your nearest rival, **Up** protects you and **Down** plays safe. With Team Attack on, Pros try to avoid hitting nearby or recovering allies. [Read the doubles controls and timing guide](docs/play.md#doubles-pro-ai).

## Play Classic

To try a [trained Solo partner and rivals](docs/pro-ai.md) on a prepared checkout, use `make solo ROUTE=first AI=adaptive PARTNER=pro`. Add `FIGHT=1` to retry the opener without career credit.

Close Dolphin, plug in your controller and run one command from the prepared Linux project folder. These short Runs have seven fights, two starting Hearts and unlimited continues.

| Who’s playing | Start here |
| --- | --- |
| True Solo | `make solo ROUTE=first` |
| Classic Outnumbered | `make solo ROUTE=first SOLO_SCALING=outnumbered` |
| Solo with a CPU | `make solo ROUTE=first PARTNER=cpu` |
| Two on one screen | `make classic ROUTE=first` |
| Linux host and Windows guest | `make native-classic ROUTE=first` |

Try [Melee’s character select](docs/play.md#native-solo-character-select) with a CPU partner using `make solo PARTNER=cpu ROUTE=first SELECT=native`. Place your coin with **A**, undo with **B**, then press **Start** to fight.

**Windows guest.** Extract `dist/Last-Heart-Windows.zip` into a fresh folder and drag your own NTSC 1.02 ISO onto `Join.cmd`. Paste P1’s private HOST line and send the JOIN reply back privately. See the [one-page instructions](docs/quick-start.txt) or [connection checks](docs/native.md#check-before-pairing).

1. **Pick your fighter.** Move on the [roster](docs/play.md#character-select) and press **A** to pick. **B** takes it back. Press **A** again to ready, or **Start** to ready immediately. Before Ready, hold a shield trigger to preview the route. Press **Y** to change local rules or your Solo partner. Online, P1 sets the rules at launch.
2. **Earn a Heart.** Meet the fight goal. In doubles, beat the opening pair with both teammates alive. Damage carries over. A teammate who fell returns at 100%.
3. **Use the [Sanctuary](docs/play.md#sanctuary).** Press **A** under a Heart or as you jump through it. Your friend can agree with **A** anywhere. **B** cancels your choice. P1 runs right into the portal to leave. Skip both Hearts to save. Hold **Z** and tap **X** for team stats.
4. **Review a loss.** Hold **Z** to see the recap. Release, then both press **A** to continue at 0% with your remaining Hearts. Solo confirms once.

### Try the featured route

Jump straight to Boss Duo with `make solo PARTNER=cpu ROUTE=boss FIGHT=final`. [Single-fight practice](docs/play.md#practice-a-single-fight) lets you retry at 0% without affecting your career. For the complete Run use the command below.

```sh
make solo PARTNER=cpu ROUTE=boss
```

Run `make routes` to see all three choices, including a 13-fight Doubles Run. Replace `solo PARTNER=cpu` with `classic` or `native-classic` to play with a friend. Named teams appear on fights 3 and 6. The final pair has two stocks each. See [all settings](docs/play.md#run-settings) for Elite, Encore and the [Doubles challenges](docs/play.md#fight-challenges).

- Press **X** in the lobby for [Clean Sweep](docs/play.md#optional-clean-sweep). Hold **Z** for [trophies](docs/records.md#trophy-room) and tap **X** there to cycle unlocked skies. Check local records with `make records`.
- The local `dist/Rest-to-Victory.pdf` includes an assisted Solo clear. Use `dist/Rest-to-Victory-Lite.pdf` for the same controls without video. Regular fights start both rivals at 0%.
- The Linux host and Windows guest have been tested together under Wine on a simulated link. [Two physical computers](.scratch/native/issues/04-live.md) still need a playtest.

## Other ways to play

**Play the campaign online with a friend.** On the prepared Linux host run `make remote`. Send `dist/last-heart-guest.zip` to the Windows player and follow the [private pairing steps](docs/remote.md). P2 plays in Chrome with extra streaming delay. A real internet playtest is still pending.

**Play together on one Linux computer.** Two players pick fighters and ready up in one window. Beat the first team, agree on a Heart vote, then face a different pair with your remaining damage. A rematch stays in the same room.

On the prepared machine, choose **Rehearsal** in the SDL menu or run `make play` from the repo root. P1 chooses with **A/D** and confirms with **F**. P2 uses **←/→** and **J**. For a guided test of the vote, run `make practice`.

The two-fight rehearsal lobby shows controller assignments. Press H and L before readying up to opt into [Clean Sweep](docs/play.md#optional-clean-sweep), or X on both pads. The route previews both CPU teams. The result shows KOs and damage for the Run.

See [controls and setup](docs/play.md) or try the [two-window rehearsal](docs/play.md#host-and-guest-rehearsal).

**Testing native play without the campaign?** Run `make arena-online` on the prepared Linux checkout to open stock Melee Unlocked. Follow the [private Arena guide](docs/friend.md) together. Run `make friend-kit` for a text copy and optional offline checks. The first test is two people against two 20XX bots. The [native cross-platform test](docs/arena-check.md#remote-test) is still open.

## Try a Run

From the repo root with Make and a C++17 compiler, run `make rehearse`. No game image, accounts or network needed. With Python 3 installed, run `make test` for the rules, command-line checks and replay parser.

For a custom script, supply both players' finishing percentages in A/B order, their agreed choice, then both final percentages. Use `out` for a knockout.

```sh
./build/rehearse 37 81 heal-b out 64
./build/rehearse out 81 save 64 out
./build/rehearse out out
```

The first example starts the second fight at 37% and 0% with no Hearts left. Choices are `save`, `heal-a` and `heal-b`. Each script assumes a decisive one-stock fight. If both players are out, the team loses. A lone knockout returns at 100% before healing for this playtest.

The executable supplies matching confirmations. The [Run interface](src/run.hpp) also handles disagreement by asking both players again, ignores delayed messages from older ballots and Runs, and interrupts on disconnect.

## Start here

1. [Read the game brief](docs/game-brief.md) for the three campaign modes and planned build order.
2. [Run two local clients](docs/local-transition.md) with a private Melee Unlocked test host on Linux.
3. [Test a private room with a friend](docs/arena-check.md#remote-test) on the unmodified release to verify the online baseline.
4. [Follow the first playable spec](.scratch/first-run/spec.md) to join those pieces.

Run `make playtest` for offline regression checks. See [the playtest guide](docs/playtests.md) for blind Mistral goals, UI audits, visual comparisons and repeated fights.

For an opt-in [Mistral Solo playtest](docs/play.md#let-mistral-test-solo), run `make test-mistral PLAYTEST_ARGS="--record"` on the prepared Linux machine.

Run `python3 tools/next.py` to see available work. The [platform map](.scratch/platform/map.md) tracks technical uncertainty. The [Classic tickets](.scratch/campaign/issues/) track delivery.

The repo contains the campaign, a small host patch and test tools. Keep game data, accounts and local playtest files outside version control.
