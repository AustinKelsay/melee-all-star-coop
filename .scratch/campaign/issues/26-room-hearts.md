# Make the healing spots visible in the playable room

Status: resolved

Blocked by: 24

## Acceptance checks

Improve the room itself. Make it clear where to heal as players run and jump, with visible Hearts, a player target and a clear change when a Heart is used. Show the right remaining stock and damage. Preserve zero-Heart play, Solo assistance for the CPU partner and the ability to save everything. Restore route and defeated-team inspection without taking away jump or movement. Check how the native countdown, exit announcement and decorative trophies can be improved in this private build. Keep all original game resources local.

## Comments

- Each Heart now floats over a marked ground zone that follows the camera. A chooses the nearby heal or agrees with an existing proposal, B returns your vote to Save. A sustained crouch remains available. Z opens the actual defeated roster. Browse the route with the stick, release and center to play. Keyboard equivalents are in `docs/play.md`. The effects are original overlays over the player's installed stage. The stock library, stage scenery, Ready / Go countdown, exit announcement and decorative trophies are unchanged.
- Both seats begin on Save. Separate votes resolve through the existing Run ballot on the portal report. A disagreement returns the players to the same room with unchanged damage and Hearts. Same-frame picks see the same previous choices regardless of processing order. Solo mirrors P1. The local stage still ends on P1's portal collision.
- `make -j4 test test-pads test-classic-room` passed. Covered projection, duplicate or held input, split, simultaneous choices, zero inventory, guide navigation for 7/13/25, return-to-neutral and an emulated adapter on port 4. Caught and fixed a case where simultaneous opposing picks could be interpreted as consent.
- `SANCTUARY=walk COOP_TEST_CLASSIC=1 COOP_CAPTURE=1 python3 tools/arena_window.py practice` passed with two local engines. Checked P2's roster, route, finale and return images. `COOP_TEST_WALK_SPLIT=1` also passed. Each side recorded the initial 5% and 8% again after a split with four Hearts, then agreed, entered the next fight at 0% and 8% with three Hearts and recorded matching room states.
- The same display test in `setup` with the local recording harness passed. Solo carried 100% and 84% into the room and exited at 0% and 84% with two Hearts. The silent Xvfb captures under `dist/Playable-Sanctuary/Heart-Room` precede a small prompt clarification, the simultaneous-input fix and the starting-damage line. No live player profile, physical pad, audio or remote-human test.
- `tools/arena/build.sh`, `make native-portable`, `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed on 089f3dd304ddd2a3f0da5b10. Paired rooms still use the ballot until ticket 25.
