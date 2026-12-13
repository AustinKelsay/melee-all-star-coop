# Decide when to take the Heart or risk a bigger reward

Status: resolved
Blocked by: 02

## Acceptance checks

At the second fork, offer a Cache and a Captain. At the third, offer a Spring and a Summit. State the actual reward before the decision and after the confirmed fight. Keep goals off, revives, split votes, retries, late results, the map and the Rest preview consistent. Reset on a fresh Run.

## Comments

See the [campaign plan](../spec.md).

- `build/test-adventure` first failed when the Cache did not add a Heart. Added the repeating three decisions on fights 2, 4 and 6 and their later counterparts. The 600 seeded playthroughs and focused cases cover timing, slot order, misses, partial wins, retries, duplicate reports, revived teammates and Clean Sweep. The goal counter is separate from actual Hearts and team recovery.
- `build/test-room-hearts` first showed a two-Heart Captain as a one-Heart Trial. It now checks separate stock and goal rewards, a missed goal that still pays and the original damage gap after a heal. `build/test-awards` caught missing mode checks in the award calculator. The launcher already excluded branching campaigns. Both now enforce the Classic-only rule.
- `make -j2 test test-pads test-classic-room test-desktop-pads test-journey-presets test-classic-presets` passed with 129 Python tests and 11,664 presets per mode. The paired menu and walk harness takes a split, a Captain loss, continue and two-Heart win, then a Summit win including a fallen P2. Route and challenge previews show named options and real Cache balances. Rechecked the two targeted binaries, Linux build and preflight after the last text pass.
- `COOP_TEST_JOURNEY=adventure COOP_TEST_ELITE=1 COOP_TEST_SCOUT=1 COOP_TEST_AUDIO=1 COOP_TEST_MENU_RELEASE=1 COOP_CAPTURE=1 python3 tools/arena_window.py boss-easy` cleared 7 fights on an isolated display, 6 room music changes, 3 goals and the first fork on seed 33812. The Cache changed 2 Hearts to 3 before voting. On the Summit the final damage was 27/13 but the gains were 27/0. The miss was correct. Added the measured gap to both Sanctuary layouts. The Solo counterpart retried the Captain and showed both Hearts earned. These checks use accelerated Practice opponents. See [05](05-playthroughs.md) for completed playthroughs, unassisted openings and the guest.
