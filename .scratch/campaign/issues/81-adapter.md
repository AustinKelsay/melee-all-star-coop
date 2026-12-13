# Give the launcher one GameCube reader and show connected ports

Status: resolved
Blocked by: 80

## Acceptance checks

Use the game's SDL policy so the dedicated GameCube reader has no competing SDL GameCube driver. Report the currently connected GameCube ports. Retain standard gamepad and keyboard support when the adapter has no connected pads. Verify with simulated inputs and leave physical verification on [74](74-feel.md).

## Comments

Two consecutive menu starts reported a busy USB interface. Both game starts read port 4 successfully. The menu and the game initialize the same dedicated adapter reader. Only the game disabled SDL's second GameCube reader. The logs do not identify the owner of the busy interface.

The launcher sets the game's GameCube driver hint before SDL initializes. The menu watches the dedicated reader’s port mask and refreshes the visible label as controllers connect or disconnect. It still accepts SDL gamepads and keyboard input.

- The initial `make test-desktop-pads` failed with SDL GameCube support still enabled. After the change the simulated port 4 selected fullscreen, couch and First run. The test disconnected that adapter before the virtual SDL pad chose the Melee roster and launched.
- An isolated Xvfb capture with a simulated USB reader showed GC PORT 4, GC PORTS 1 + 2 + 3 + 4, then KEYBOARD.
- `make -j3 build/last-heart-menu test test-pads test-desktop-pads test-classic-room test-classic-presets` passed with 88 Python tests and 7,776 presets. `PYTHONPATH=tools python3 -m native.check_portable` verified the unchanged Windows ZIP against the Linux version.
- No physical USB device was opened for verification. A separate process could still be holding the adapter on a live launch.
