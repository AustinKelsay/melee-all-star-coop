# Share Classic settings and advance the playable game together

Status: resolved

Blocked by: 02

## Acceptance checks

Launch local and paired Classic with matching settings, real CPU levels and dynamic screens. Keep short playtest behavior.

## Comments

- Added local and native Classic launchers. The host chooses length, difficulty and optional seed. The invitation carries the same settings to the guest, with a build check and matching reply. Both screens show progress, opponent previews and remaining resources.
- `make test test-classic-room test-pads` passed. Two isolated processes drove the real campaign gates with simulated input and results through all 13 stops, one wipe, empty Hearts, the finale and a fresh Run. The test checks both opponents and the actual CPU level bytes. Pad tests use simulated hardware.
- `COOP_TEST_CLASSIC=1 make native-check` passed with two Linux game clients on a private impaired link. Replays agreed on three games including one heal and one continue. Fixed duplicate setup and split-vote log messages found on this pass. The packaging ticket verifies stricter log checks.
