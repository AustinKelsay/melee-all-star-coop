# Play Classic locally with a CPU teammate

Status: resolved

Blocked by: 06

## Acceptance checks

One player can pick their fighter, play with a CPU partner, choose heals and continue without a second controller. Both local clients must see the same CPU and real stakes. Preserve the two-player campaign.

## Comments

- `make -j4 test test-pads test-classic-room` passed, including single-player menu decisions, held-button protection, two-player controls and four Classic room configurations.
- `python3 tools/arena_window.py solo` passed on two local clients under Xvfb. The first fight started at 0% for all four fighters. The replays agreed. With only P1 input, P2 scored both KOs. P1 was out, so Stand Together awarded no Heart. A single P1 confirmation advanced to fight two, carrying 100% and 152%.
- Launched the seven-fight Easy seed 33811 with a physical GameCube controller and confirmed entry into the first fight. No full physical Run or remote multiplayer test in this check.
