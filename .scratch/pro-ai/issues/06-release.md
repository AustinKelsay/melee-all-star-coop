# Play the integrated build and verify a Windows guest

Status: ready-for-agent
Blocked by: 05, 07, 08, 09, 11, 12, 13, 14, 15, 16, 17, 18, 19

## Acceptance checks

Bring in completed adjacent work safely. Recheck command, roster, room, retry, final score and packet loss paths with a matching Linux and Windows release. Document supported models and constraints, preserve a recovery pair and hand off the physical playtest.

## Comments

- The earlier `pro-solo` on `179e5045e1852394cd7a40e4` cleared all seven fights in 16 attempts. `PYTHONPATH=tools python3 tools/full_classic.py .local/arena/play.XT3Awm` independently passed both recordings, 14 distinct rivals, six visits, nine continues and matching scores and records. Virtual P1 used movement and attacks, with extra movement through the same private window once in scene 16. No benefit was injected. Replacing a running shell file during development broke that launcher’s exit. Both versions pass syntax checks independently. The release must make a fresh end-to-end exit with unchanged launch files.
- Integrated through main `5367c25` on this branch. Separately compiled its `--route` preview and this branch's and compared all ordinary length, difficulty, stage, AI, items, lineup, goals and finale combinations at seeds 0, 33811 and 4294967295. All 34,992 outputs per mode (104,976 total) matched by SHA-256. `make -s test-classic-presets test-journey-presets` passed 27,216 settings per mode including trained styles, in both invitation directions and the C++ preview.
- `make routes pro-ai-check`, the First and 112 previews, `python3 -m native.check_portable` with tools on the import path, a network-isolated `make native-preflight` and clean Linux and Windows patch applications all passed. The 176 Python tests before fork coverage passed inside the private network namespace. An outer namespace with extra capabilities blocked nested Bubblewrap, so `make test-pads test-classic-room test-desktop-pads` then passed using the targets’ own isolation. `COOP_TEST_DESKTOP=1 COOP_TEST_DESKTOP_BACK=1 COOP_TEST_MODE=adventure COOP_TEST_PLAYER_ROUTE=1 python3 tools/arena_window.py play` passed through both roster returns, the ordinary couch opening, Trial, a heal, undo and fight two with 0% and 100% and one Heart (`play.PdWBGY`).
- Fresh `SELECT=doubles COOP_TEST_BATTLE_INPUTS=1 COOP_TEST_ADAPTIVE=1 COOP_CHECK_COMMANDS=1 COOP_TEST_CLASSIC=1 SANCTUARY=menu tools/native/wine.sh native-live` on `ea9d3a30a24e9923a3c66023` (`native.96ar60_g`) passed both virtual keyboards from 0%, 5,581 matching states plus confirmed inputs, 230 dropped packets, 81–82 ms median, 327 rollbacks, six frames deepest, no desync and a matching guest report. This was Wine and Linux on the same machine’s isolated virtual link.

- Relinked the private clock exercise against the current Linux and Windows inference objects and the machines' respective verified runtimes. All six models at each of 18, 19, 20, 21 and 22 frames passed on both builds. Each of the 60 cases kept 362 controls on time, including the expected holds after clock advances, then passed three fresh starts and a forced reset. No late-answer warnings. The isolated Wine runtime warned about CPU topology. These artificial observations check delivery, not real-time performance on a player's computer.
- Added a regression that initially rejected the two Plus styles when an ordinary 20XX CPU was present. The full-run verifier now recognizes all four trained styles. Both saved attempts on both clients passed on `play.X9bmSP`, `play.KrrOIj` and `play.0lIzOc`.
- On Adventure seed 1092 the first virtual Solo test `play.9riZqs` lost four openers. Its longest try had the test player at the edge for 4,909 of 5,824 live frames, with 533 frames of rightward C-stick input and none leftward. A few extra movement or C-stick presses in that private P1 window on the last two attempts did not clear the fight. The next failing test covered the missing direction. The scripted Solo attack sequence now tries both directions, with no gameplay changes. The first new recording had 52 rightward frames and 48 leftward. Both ordinary CPU and model controls remained autonomous.

- `COOP_TEST_PRO_FORK=trial python3 tools/arena_window.py solo` caught a real gap in `play.sbpoRs`. The named opponents loaded after Sanctuary but their pads stayed neutral. Paused release for [16](16-transition.md).

- Rehearsing the final Elite fight on `4bb16f1b832a6376c7231dca` exposed a misleading partner label at both P2 positions on the continue screen. Paused for [18](18-results.md).
