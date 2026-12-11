# Melee All-Star Co-op

Two friends, one private room, a gauntlet of CPU teams. Your damage follows you between fights. You share a limited supply of Hearts.

**Two local clients can play back-to-back fights in one private Arena room.** Each client controls a different fighter, changes its own CPU and sends its own Heart vote. [Two-player tests](docs/local-transition.md#two-player-checks) use scripted inputs on one computer, with optional [simulated network conditions](docs/local-transition.md#simulated-network). Playing with a friend still needs a two-computer test and interactive controls.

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

## First playable

Connect once, beat a CPU team, decide who gets a Heart, then face a different team with the remaining damage. Win or lose together and restart in the same room.

## Start here

1. [Read the game brief](docs/game-brief.md) for the intended feel and the one big design question.
2. [Run two local clients](docs/local-transition.md) with a private Melee Unlocked test host on Linux.
3. [Test a private room with a friend](docs/arena-check.md#remote-test) on the unmodified release to verify the online baseline.
4. [Follow the first playable spec](.scratch/first-run/spec.md) to join those pieces.

Run `python3 tools/next.py` to see available work. The [platform map](.scratch/platform/map.md) tracks technical uncertainty. The [campaign tickets](.scratch/first-run/issues/) track delivery.

The repo contains the campaign, a small host patch and test tools. Keep game data, accounts and local playtest files outside version control.
