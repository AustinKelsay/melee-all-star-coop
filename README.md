# Melee All-Star Co-op

Two friends, one private room, a gauntlet of CPU teams. Your damage follows you between fights. You share a limited supply of Hearts.

## Play Classic

**Playing alone?** Run `make solo LENGTH=7 DIFFICULTY=easy` on the prepared Linux computer. Pick your fighter with the stick. Press **Y** to change your partner, level and rules, then **A** to apply. Press **A** in the lobby to start. You decide when to heal or continue.

On the prepared Linux computer, use `make classic` for two players sharing a screen, or `make native-classic` to host a private rollback game. Both start a shuffled 13-fight Run on Normal. Win together, vote on healing, and save enough Hearts for the elite pair on Final Destination.

**With a Windows friend** send the current `dist/Last-Heart-Windows.zip`. Your friend extracts it into a fresh folder and drags their own ISO onto `Join.cmd`. Exchange the HOST and JOIN lines privately. The host’s choices travel with the invite. See the [pairing guide](docs/native.md) for checks and troubleshooting.

- Press **Y** before either local player locks in to change the [Run settings](docs/play.md#run-settings). Native hosts set the rules when launching.
- Choose **Lineup → Themed** or add `LINEUP=themed` for a tougher named duo every third fight.
- Select **Goals → Doubles** for a [timed double elimination, a KO each, damage from both players and team KO credit](docs/play.md#fight-challenges). Earn two in one Run to unlock [Double Act](docs/records.md). Try `make solo GOALS=doubles SEED=33811`.
- Select **Goals → Teamwork** to earn Hearts together. For a short test with both new options, try `make solo LENGTH=7 DIFFICULTY=easy SEED=33811 LINEUP=themed GOALS=teamwork`.
- Try [Clean Sweep](docs/play.md#optional-clean-sweep) by pressing **X** before Ready. Your CPU partner joins automatically in Solo. With a friend, wait for both sides to show **ON**. Fight bonuses remain available either way.
- Choose **Finale → Encore** for one extra enemy stock or **Boss Duo** for two. Try `make solo LENGTH=7 DIFFICULTY=easy SEED=33811 FINALE=boss`.
- Hold either shield trigger at fighter select to see the route. Use **R** on keyboard or **U** for shared-screen P2. Tap down to check the finale. On Themed routes, keep holding the guide and tap **A** to jump to the next named team (**F** on either computer, **J** for shared-screen P2). This also works while holding **Z** in the Sanctuary.
- Hold **Z** at character select for your [trophy room](docs/records.md#trophy-room). Use **Q** on keyboard or **O** for shared-screen P2. Tap **X** while viewing trophies to cycle unlocked skies. A first Classic clear unlocks Sunrise. Run `make records` for personal bests.
- For a first session, try `make native-classic LENGTH=7 DIFFICULTY=easy` for unlimited continues.
- Add `SEED=42` to replay a lineup or `PRACTICE=1` for automated combat with manual votes.
- See [Classic rules and controls](docs/play.md#classic) for all options. The original two-fight rehearsal is available with `make native-host` or `make play`.

**Run through the [Sanctuary](docs/play.md#sanctuary).** Try `make solo LENGTH=7 DIFFICULTY=easy` or `make classic` for two players on one screen. After a win, move around as your fighters. Press **A** at a Heart to choose who heals. Your partner presses **A** to agree. Hold **Z** for the roster and map. Run right onto the portal as P1 to leave. Host a private rollback game with `make native-classic`. The invite selects the same room for your guest. Add `SANCTUARY=menu` to keep the Rest ballot.

**Earn extra Hearts.** One fight in every three offers an optional [team challenge](docs/play.md#fight-challenges). Meet the goal to earn a Heart you can spend immediately. For a first-fight challenge, run `make native-classic SEED=33811`. Both players must survive to earn the bonus. A miss lets the Run continue.

This private build still needs testing on two physical computers.

## Other ways to play

**Play the campaign online with a friend.** On the prepared Linux host run `make remote`. Send `dist/last-heart-guest.zip` to the Windows player and follow the [private pairing steps](docs/remote.md). P2 plays in Chrome with extra streaming delay. A real internet playtest is still pending.

**Play together on one Linux computer.** Two players pick fighters and ready up in one window. Beat the first team, agree on a Heart vote, then face a different pair with your remaining damage. A rematch stays in the same room.

On the prepared machine, open **The Last Heart** from the app launcher or run `make play` from the repo root. P1 chooses with **A/D** and confirms with **F**. P2 uses **←/→** and **J**. For a guided test of the vote, run `make practice`.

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

Run `python3 tools/next.py` to see available work. The [platform map](.scratch/platform/map.md) tracks technical uncertainty. The [Classic tickets](.scratch/campaign/issues/) track delivery.

The repo contains the campaign, a small host patch and test tools. Keep game data, accounts and local playtest files outside version control.
