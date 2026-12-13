# Choose both teammates on the game's character select

Status: resolved
Blocked by: 75

## Acceptance checks

Test the installed two-seat Doubles screen in a private room with search disabled. Route its CPU, local partner and remote pick events to Classic. Keep the host in charge of rules. Confirm both costumes and fighters in both recordings. Exercise cancellation, disconnect, retry and reselect on Linux and with the matching Windows guest. Keep the existing selector available until these paths pass.

## Comments

The two-seat screen normally starts matchmaking. Classic must take ownership of Start before this screen is used.

## Implementation and checks

The opt-in [team roster](../../../docs/play.md#native-team-select) uses the installed game’s two doors, hands and coins. Classic supplies the private lobby view, handles Start and rejects searches, invites and rules changes from the room. The invitation carries the host’s choice. Both players pick independently. Either can start on the couch once both coins are down. In a paired room both players must ready and Ready is final. Scripted Practice, streaming and the grid keep their usual controls.

The first couch run exposed a default Fox coin in seat two. Temporarily drawing the door as empty only on an unsolicited pick returns the coin and keeps the glove visible. Tested both 4:3 and widescreen in isolated Xvfb sessions. The local doors can still show red even when the heading and actual team have changed. Read the heading. Keep the grid as default pending a physical playtest.

- `make -j3 test test-pads test-classic-room test-classic-presets` passed. Checks include 84 Python tests, 7,776 presets, blocked search, no lock on held Start, independent undo, virtual couch disconnect and replacement, and simulated guest adapter port four before and after locking.
- `tools/arena/build.sh`, `UV_OFFLINE=1 make native-portable` and `UV_OFFLINE=1 make native-preflight` passed for matching build `1176f45b484592720aca180e`. Saved the previous pair under `.local/fallback-b13bb6f` and `dist/Last-Heart-Windows-b13bb6f.zip`.
- `SELECT=native COOP_CAPTURE=1 python3 tools/arena_window.py fight-couch` (play.KPSzvw) selected, lifted and replaced both coins. Changed the fight to 10 and retried after both voted. Both recordings on both attempts show fighters 22 and 7, green team, costumes 3 and 0, with manual movement and no career credit.
- `SELECT=doubles COOP_CAPTURE=1 python3 tools/arena_window.py fight-solo` (play.dPVYhl) changed the CPU in settings. The game reported the CPU pick. Boss Duo and retry both used fighters 22 and 19 with costumes 3 and 3. `SELECT=doubles COOP_CAPTURE=1 python3 tools/arena_window.py reselect` (play.g0ZCXy and play.QzHVU0) quit without credit, reopened without a coin and started with fighter 2 instead of 22.
- `SELECT=native COOP_TEST_CLASSIC=1 COOP_CAPTURE=1 tools/native/wine.sh native-live` (native.w4hqbwoo) passed on the isolated simulated regional link with the extracted Windows kit. Both players picked, lifted, picked again and readied. Both recordings agreed on fighters 22 and 7 and costumes 3 and 0. 75 dropped packets, 30 rollbacks up to seven frames. Repeated with `COOP_TEST_RULES=1 COOP_TEST_GOAL_RETRY=1` (native.vtdwbc2s). Two attempts, one shared continue, 173 dropped packets, 63 rollbacks up to seven frames. Host settings survived and no goal credit was awarded. No reported desyncs.
- `COOP_TEST_CLASSIC=1 COOP_TEST_SELECT=1 python3 tools/arena_window.py play` (play.sk1hAN) passed the unchanged grid path with both players moving independently.
- `SELECT=native COOP_TEST_CLASSIC=1 COOP_CAPTURE=1 COOP_TEST_SELECT_LEAVE=1 tools/native/wine.sh native-live` (native.e_8cfitt) closed the Linux host after guest Ready. The Windows guest reported the disconnect and exited. Neither side started a fight or earned credit.

These tests used isolated keyboard input, simulated controllers and Wine. Physical controllers, speaker playback, native Windows hardware and a real remote session remain unverified.
