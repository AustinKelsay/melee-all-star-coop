# Choose a captain encounter and beat the two-stock leader

Status: resolved
Blocked by: 01

## Acceptance checks

Players can select Captains in Rules or with LINEUP. Keep the first rival's extra stock attached to that fighter in either slot order. Verify the map, setup, challenge credit, retry, scoreboard, recap, seed round trip and ordinary Classic. Use the same fight rule for a harder optional path.

## Comments

See the [campaign plan](../spec.md).

- The new lineup first failed at settings parsing and the retry-room test first failed to find the leader's second stock. `make -s test-classic-room` now drives two local campaign clients in mirrored slot orders. In the seed 1 Hard Doubles case they lose fight 3, retry, ignore a first-stock KO for Full Credit, count both final KOs, and keep the three-stock fight out of finale history.
- `make -j3 test test-pads test-classic-room test-desktop-pads test-journey-presets test-classic-presets` passed. The offline presets cover 11,664 per campaign with both invite directions and the public route preview. Score tests check corrected samples and trailing zero-stock frames. Career tests cover Captains replays and exclude both branching modes.
- `JOBS=5 tools/arena/build.sh && UV_OFFLINE=1 make native-preflight` passed. In `COOP_CAPTURE=1 python3 tools/arena_window.py fight-captain` a private display showed the native roster, stock card and Full Credit together on Battlefield. The first opening used two stocks on Link and one on Young Link. Check the completed practice retry and both guest builds in [05](05-playthroughs.md). No physical controller or remote opponent was used.
