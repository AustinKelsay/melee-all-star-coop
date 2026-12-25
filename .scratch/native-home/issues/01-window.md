# Play a local Run in the menu window

Status: resolved
Blocked by: none

## Player outcome
Choose a local campaign on a controller. Play in that same window and return to the highlighted choice. Keep the full launcher available.

## Acceptance checks
Check an isolated display, focus, resize, re-entry and a failed start. Exercise Solo, Couch and the escape to the full launcher. Preserve the original SDL fallback. Check compact and wide layouts, hold guards and campaign preset parity.

## Comments
- The old Solo grid and the separate full launcher remain reachable. Local desktop play now uses a persistent SDL window, the existing presets and Melee's roster. The parent releases the adapter for gameplay and reopens it on return.
- Private Xvfb rehearsal on Linux verified one top-level window, keyboard focus, coin placement, lift, hold Back, re-entry into Couch and clean exit. Reproduced a second coin placement on hold and stale video after resize, then verified both fixes at 1152×648 and 800×600. Deliberately missing disc returned to the Run menu with a Setup hint. See `make test-home-window` for the repeatable check.
- `make test` passed 329 Python tests and the offline programs. Menu tests cover hold guards and dispatch to the full launcher. No physical pad, remote session or Windows desktop playtest.
- `make test-home-window` passed through a third roster entry into actual Solo combat, then closed the parent cleanly. The game used the private display and temporary preferences and records.
