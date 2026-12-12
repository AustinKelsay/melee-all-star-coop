# Play the lineup from a personal best

Status: resolved

Blocked by: 65

## Acceptance checks

Show the Linux command to play each personal best again. Use its mode, actual settings and seed. Cover the legacy defaults and every current rule in a round trip to the normal launch and preview. Keep local data and invitations out of the command. Leave the lobby and database unchanged.

## Comments

- Two tests first failed because no commands appeared. `make records` now prints a command beside each personal best, including legacy Runs, with the actual confirmed settings. Checked untouched lobby output, seed zero, maximum seed and a later worse attempt.
- Parsed the Solo opener from ticket 65 directly without registering it. The record command reproduced both original previews and all three launcher dry runs byte for byte. Checked all 7,776 combinations against the invite parser and compared 61 sampled command previews against the C++ route. No real career was changed.
- `make -j3 test test-classic-room test-classic-presets test-pads` passed with 81 Python tests, 7,776 invitation and preview checks, paired simulations and virtual pads. No online connection made.
