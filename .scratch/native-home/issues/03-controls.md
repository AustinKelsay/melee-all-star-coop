# Check controller handoff through a complete local launch

Status: resolved
Blocked by: 01

## Player outcome
The controller that launches quick play can navigate again when the game returns. Confirm settings navigation reaches the intended partner.

## Acceptance checks
Simulate the native menu on a private display with no hardware. Verify held inputs, handoff and reacquisition. Run the existing controller suite.

## Comments
- During final verification, `make test-pads` stopped at the old Solo partner selection step. It moved left on the Partner mode row, which now changes the number of players. Move down to the fighter row first and check the destination explicitly.
- `make test-home-pads` passed with a simulated adapter on port 4, virtual SDL controller and stub game process inside a private display. The menu released the inputs twice, accepted a fresh Back after re-entry and ignored held Start.
- `make -j4 test-hud test-classic-room test-desktop-pads test-pads test` passed together, including 329 Python tests, 3,160 HUD frames and both private campaign seats. No physical pad buttons were pressed.
- Rebuilt the Linux host and matching Windows kit with `bash tools/arena/build.sh` and `UV_OFFLINE=1 make native-portable`. The Windows ZIP verifier and `make native-preflight` passed for bd9820bb84ea35370af1597b. The native quick menu is Linux only. No remote session or Windows gameplay was tested.
