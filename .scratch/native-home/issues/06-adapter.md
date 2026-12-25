# Check adapter input across transitions

Status: resolved
Blocked by: 05

## Player outcome
Test the physical reader and automatic reacquisition without changing machine settings.

## Acceptance checks
Check for competing games first. Distinguish hardware reports from physical gameplay.

## Comments
- Checked for competing games. A temporary local probe linked gc_adapter.cpp, input.hpp and Home::step with action dispatch disabled. It opened, read and released the real adapter successfully six times across two trials. See the dated Last Heart controller note in the machine setup record.
- No physical A, B or stick movement was observed in the 40-second input check. Hands-on feel and gameplay still need a player. No machine or network settings changed.
- `make -j4 test-hud test-classic-room test-desktop-pads test-pads test` passed. This included simulated GC and SDL controls, the two adapter handoffs in the menu harness, both private game seats, 329 Python tests and six overlay resolutions.
- Linux host and matching Windows ZIP built with `bash tools/arena/build.sh` and `UV_OFFLINE=1 make native-portable`. ZIP verification and `make native-preflight` passed for 10561e8b5b775c08467a38d8. No Windows gameplay or external peer tested.
