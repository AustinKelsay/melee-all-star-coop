# Use the full display and make the Run easier to follow

Status: resolved
Blocked by: 18

## Player outcome
Keep the native game legible while picking a fighter, deciding on a Heart with a partner, playing a match and reaching results. Use the available width without stretching the game or changing its rules.

## Acceptance checks
- Compare full-size and compact renders. Preserve the stock grid, input positions and camera simulation.
- Check overlapping Sanctuary tags, heal and exit feedback, fighter previews and ready states.
- Check transitions, victory, defeat and retry using real game controls. Keep inputs live.
- Verify production builds and document the limits of the visual and two-player checks.

## Comments
- Baseline ccea38b, build b847f5b7c1c5b4abc4a9755c. Saved .local/ui19/before from the previous rehearsals. At 1152 × 648 the menu uses about 788 pixels of width, the paired Sanctuary labels overlap when both players stand by one Heart and the roster repeats the team color on a mostly empty panel.
- Enabled the engine's fit projection and 0.28 sharpness on visible Linux and Windows clients. The campaign draws in the same projection. Existing disc portraits and coin hit tests stay in place. The extra space at wide aspects shows live fighter models in default colors. Compact windows retain the native portrait and center controls.
- The launch assertions failed before the new options. The page checks failed before the placed model and later before the current hover was exposed. Added coverage for priority of a placed coin, room layout, missing stats, tenths, multiple unlocks and Practice suppression. Ran `make -j3 test test-classic-room test-pads test-desktop-pads` after the fixes. Passed 348 Python tests, C++ checks and virtual pad checks.
- Early captures used an outdated Home stamp and concurrent virtual display startup collided. Rebuilt both stamps and staggered private displays. Build 02cee31907ae9f46460eae00 passed `COOP_GAME_MENU=1 make test-home-window` and the two-seat walking Practice check, including the Heart spend and refund. Captures exposed the combat end banner on split and restarting numbers after Recap.
- Build 1c3c47db64347756f1ead4be passed `COOP_CAPTURE=1 COOP_TEST_CELEBRATION=1 SANCTUARY=walk python3 tools/arena_window.py clear` and `COOP_CAPTURE=1 COOP_TEST_LOSE=1 SANCTUARY=walk python3 tools/arena_window.py encore`. Checked victory animation, votes, return from Recap, a new seed, Continue, withdrawal, retry, Game Over and the paired replays. These are assisted finale rehearsals. Confirmed award selection by test, without claiming a real career clear.
- At 800 × 600 and 2536 × 1390, selected a fighter through the desktop launcher on private X displays. The first high-resolution simulated tap was too short to reach the grid under software rendering. A longer hold revealed stale previews when leaving an icon. The game now reads the current local hover state since a move off the grid sends no room message.
- Moved the online Sanctuary strip below the ping line after checking both clients. Build ca36b2368b36d5e02fb13f2d passed the Windows ZIP rehearsal with a Linux host under an isolated regional simulation. Checked stacked tags, split, guide, agreement, undo, the gate and the following fight. Saved local development captures in .local/ui19.
- On 4352956c70aa1aa975ba11d1, `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_OBJECTS=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` passed with 326 rollbacks and 80–85 ms match medians. This used two local clients, simulated packet loss, private displays and no audio device. No remote player, Windows hardware, MSVC build, physical pad playthrough or listening test.
- A further pass showed the native random corner could send a placeholder fighter, and the sent hover could trail the changing portrait. Followed the visible native portrait index directly. On b1e89a392c6093e69593ac75 the 1152 × 648 sweep showed a question mark, Falco, Fox, Ness and Ready matching the coin. The Windows rehearsal above predates this last roster-only adjustment.
- Final build and packaging passed `make engine-rooms && make build/last-heart-home`, `make native-portable && make native-preflight && make native-kit && tools/native/check-kit.sh` and the full test command above. Relaunched only from idle Home. The real desktop uses 3× internal rendering at 2536 × 1390. Did not send input to the desktop.
- Repeated the final roster sweep at 2536 × 1390, checked Falco, Fox, Ness and the placed coin on Ness. Validated all 32 in-game captures in the local comparison gallery.
