# Pick a featured Classic route

Status: resolved

Blocked by: none

## Acceptance checks

List the routes without opening a game. Launch First, Boss or Doubles from Solo, couch or a native host, preview the same fights and allow individual settings to override the preset. Reject unknown names. Leave the ordinary random launch intact.

## Comments

- The new launcher test first saw a random Normal game for every shortcut. All three named routes now use the existing launchers. Checked five command lines per route, a seed of zero with overrides, invalid names and unchanged random launches. Both previews were byte-identical to the expanded commands for all three routes.
- Ran `make solo ROUTE=boss` on private Xvfb with virtual keyboard input via a disposable copy of the window harness. The actual finale preview showed Peach and Marth at level 6 with two stocks each. Both recordings of the unassisted opener matched on states, movement, 0% starts, Dream Land, level 1 rivals, Vanilla and Curated items. P1 fell, the CPU partner took both KOs and survived at 31%, Fast Friends missed, two Hearts remained. No career marker. Private evidence in .local/arena/play.Pj2FGG. Only the opening fight was played here.
- `make -j3 test test-classic-room test-classic-presets` passed 79 Python tests, the C++ suites and 7,776 presets. Native preflight and portable validation agreed on c579092c1d1ef24b1f3feb18. Linux and Windows ZIP match the morning pair byte for byte. No real peer or physical input was used. Updated dist/Tonight.txt locally.
