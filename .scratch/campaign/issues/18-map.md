# Look ahead from the Sanctuary

Status: resolved

Blocked by: 12, 13, 15

## Acceptance checks

Let either player inspect the seeded route from Rest without slowing down a quick vote. Show your current position, completed teams, upcoming themed fights, bonus offers and the finale. Verify 7, 13 and 25 fights, a split vote, a continue and held buttons. Opening a map on one computer must never change the other player’s vote.

## Comments

- Hold X at Rest to view the route on your screen. Left and right browse, up returns to next, down jumps to the finale. Release X to return to the same ballot.
- `make -j4 test test-pads test-classic-room` passed. The route tests cover 7, 13 and 25 fights, a continue, split votes and held input. A virtual GameCube controller on port 4 exercised Solo.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_TEAMWORK=1 python3 tools/arena_window.py practice` passed on Xvfb. Checked the 25-fight layout separately and recorded a seven-fight route preview locally.
- `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed. With the same flags, `tools/native/wine.sh native` passed three matches on two local clients, Linux and the Windows build under Wine. The guest browsed while the host kept its ballot. Simulated regional link, 80–83 ms match medians, 434 dropped packets, 649 rollbacks up to seven frames. Remote human play remains untested.
