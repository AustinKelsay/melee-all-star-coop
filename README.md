# Melee All-Star Co-op

Two friends, one private room, a gauntlet of CPU teams. Your damage follows you between fights. You share a limited supply of Hearts.

**Play the native campaign with a Windows friend.** Send `dist/Last-Heart-Windows.zip`. Your friend extracts it and drags their own ISO onto `Join.cmd`. No developer tools needed. For an early check, use `make native-preflight` and drag the ISO onto `Check.cmd` on Windows. Run `make native-host PRACTICE=1` on the prepared Linux host and follow the [private pairing guide](docs/native.md). This is an experimental build. Use `make native-report` or `Report.cmd` for a local troubleshooting report.

**Play the campaign online with a friend.** On the prepared Linux host run `make remote`. Send `dist/last-heart-guest.zip` to the Windows player and follow the [private pairing steps](docs/remote.md). P2 plays in Chrome with extra streaming delay. A real internet playtest is still pending.

**Play together on one Linux computer.** Two players pick fighters and ready up in one window. Beat the first team, agree on a Heart vote, then face a different pair with your remaining damage. A rematch stays in the same room.

On the prepared machine, open **The Last Heart** from the app launcher or run `make play` from the repo root. P1 chooses with **A/D** and confirms with **F**. P2 uses **←/→** and **J**. For a guided test of the vote, run `make practice`.

The lobby shows controller assignments. Press H and L before readying up to opt into [Clean Sweep](docs/play.md#optional-clean-sweep), or X on both pads. The route previews both CPU teams. The result shows KOs and damage for the Run.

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

1. [Read the game brief](docs/game-brief.md) for the intended feel and the one big design question.
2. [Run two local clients](docs/local-transition.md) with a private Melee Unlocked test host on Linux.
3. [Test a private room with a friend](docs/arena-check.md#remote-test) on the unmodified release to verify the online baseline.
4. [Follow the first playable spec](.scratch/first-run/spec.md) to join those pieces.

Run `python3 tools/next.py` to see available work. The [platform map](.scratch/platform/map.md) tracks technical uncertainty. The [campaign tickets](.scratch/first-run/issues/) track delivery.

The repo contains the campaign, a small host patch and test tools. Keep game data, accounts and local playtest files outside version control.
