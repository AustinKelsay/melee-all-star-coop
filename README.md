# Melee All-Star Co-op

Two friends, one private room, a gauntlet of CPU teams. Your damage follows you between fights. You share a limited supply of Hearts.

**Planning stage.** This repo contains the campaign design and work queue. There is no playable build yet.

## First playable

Connect once, beat a CPU team, decide who gets a Heart, then face a different team with the remaining damage. Win or lose together and restart in the same room.

## Start here

1. [Read the game brief](docs/game-brief.md) for the intended feel and the one big design question.
2. [Test two matches online](docs/arena-check.md) before committing to a game engine. The first candidate is Melee Unlocked.
3. [Rehearse a Run offline](.scratch/first-run/issues/01-rehearse-a-run.md) independently, using scripted match results.
4. [Follow the first playable spec](.scratch/first-run/spec.md) to join those pieces.

Run `python3 tools/next.py` to see available work. The [platform map](.scratch/platform/map.md) tracks technical uncertainty. The [campaign tickets](.scratch/first-run/issues/) track delivery.

The repo contains original campaign work only. Keep game data, accounts and local playtest files outside version control.
