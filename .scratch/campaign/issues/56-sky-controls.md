# Verify the Trophy Room through Solo and shared controller handling

Status: resolved

Blocked by: 53

## Acceptance checks

Drive Z and X through the simulated adapter and O and L through shared P2. Verify a held input changes the sky once, an unearned sky is skipped, and controls return to picking normally. Confirm both final opponents have two stocks in the preview and that a guest cannot see a host career. Keep all preference writes disposable.

## Comments

- The original simulated Solo fixture only offered Elite. Added a separate Boss Duo profile and a shared-screen profile in the controller test's private tmpfs. These exercise the real input, lobby, gallery and preference code. No simulated medals or saves live outside the tests.
- `make test-pads` passed. The port-four adapter stub saw both two-stock rivals. Holding Z and X for 12 frames selected Sunrise exactly once with Aurora locked. Held actions and stick movement did not change picks or Clean Sweep on release. The next fresh input changed fighter and allowed partner selection and Ready. With the shared keyboard, P2 held O, ignored P1's H and cycled both skies with L. Both preference files saved 2. A native guest holding Q saw neither medals nor sky even when given the host fixture. No physical controller tested.
- `make -j1 test test-classic-room test-classic-presets` passed with 65 Python tests, the paired room including the Boss Duo fixture, disconnects and 7,776 preset checks. Playable source and binary pair unchanged.
