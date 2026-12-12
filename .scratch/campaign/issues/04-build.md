# Exercise and package the two-player Classic build

Status: resolved

Blocked by: 03

## Acceptance checks

Check Linux and packaged Windows guests on an impaired test link. Verify replays and document commands, results and limitations.

## Comments

- `tools/arena/build.sh` and `make native-portable` built revision `f46691f50b6fb17bfd650b61`. The portable Windows ZIP SHA-256 is `0d514c7aac7a41bfccab6bec1674e21b2dc27280837f4504188dce3d6d6a367a`. Preserved the matching pre-Classic pair under the local 3d1313f backup, with `make native-original` for its host.
- `make test test-pads test-classic-room native-windows-check` passed, including 35 Python cases, C++ campaign and virtual input tests, the source kit and cross-compile checks. Two processes completed 7, 13 and 25 stops with simulated results across all four difficulties. Covered 260 Easy continues, a Very Hard wipe and fresh Run, and voting with no Hearts.
- `COOP_TEST_CLASSIC=1 python3 tools/arena_window.py practice` passed on the local shared-screen build. Confirmed the 5% / 8% win, split vote, 0% / 8% carryover, team loss, retry at 0% each and another Rest. The original `tools/arena/test.sh .local/disc.iso duo` also passed.
- `tools/arena/classic-roster.sh` exercised real CPU teams with scripted inputs and 300% openers on two headless Linux clients. One long match exceeded the initial frame budget. Increased the limit, resumed the remaining three cases with `COOP_CLASSIC=13-hard-32`, `13-veryhard-46` and `13-easy-1178` via `tools/arena/test.sh .local/disc.iso classic` and verified all 13 pairs together. All 26 opponent slots, four opening stages and four starting CPU levels matched the recorded game starts. Player states matched in each pair.
- Ran a separate local test executable with `COOP_CLASSIC=13-normal-42` on two headless Linux clients. A test-only linker wrapper credited a synthetic win at 0% each after every real engine report. All 13 fights ran in one room and the finale was on Final Destination at level 9. The replay pairs agreed on all 106,612 recorded player states. The wrapper stays outside the game builds. This checks transitions and stage setups independently of human skill.
- The same isolated tests with `COOP_CLASSIC=7-normal-42` and `COOP_CLASSIC=25-normal-42` reached level 9 on Final Destination. All 55,622 and 230,122 recorded player states respectively agreed across the two clients. Verified the distributed binaries have no test wrapper.
- `COOP_TEST_CLASSIC=1 COOP_CHECK_COMMANDS=1 tools/native/wine.sh native` first hit the 180-second software-rendering timeout during game three. Increased the test allowance and limited Mesa to four software threads inside the Wine sandbox. The rerun passed Check, Join and Report with 442 drops, median ping of 80–83 ms and 1,289 rollbacks up to seven frames. All three replay codes and scores matched, including the continue with original CPU team, level and remaining Hearts. Both reports showed zero desyncs. The guest recorded 5,026 stalls with software rendering. The harness closed the host after the third game.
- `COOP_TEST_CLASSIC=1 tools/native/wine.sh native-live` passed on the packaged Windows guest and Linux host. The unassisted opener at 0% recorded independent movement on 27 host frames and 31 guest frames. Observed 75 dropped packets, median ping of 80–83 ms and 22 rollbacks up to seven frames. The clients agreed on replays, scores and the team defeat.
- `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed. An old invite was rejected. Local test profiles had no physical adapters. Software rendering, a virtual display and an isolated network cannot establish responsiveness, sound, adapter behavior or Internet connectivity for two people. The [two-computer playtest](../../native/issues/04-live.md) remains open.
