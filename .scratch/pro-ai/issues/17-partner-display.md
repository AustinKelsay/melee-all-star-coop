# Show the selected Solo partner consistently before a fight

Status: resolved
Blocked by: 16

## Player outcome

After selecting a Pro partner, I can tell who will fight with me and whether changing the enemy style affects my teammate. The choice should still be clear on the route and after returning to the roster.

## Acceptance checks

Check a new selection on the grid and the native Doubles roster, with time for the real coin and portrait to move. Match the on-screen name with both recordings. Check ordinary and trained settings separately. Keep player choices, ownership and fight timing unchanged. Verify the common 4:3 and wider menu sizes. Keep ordinary co-op prompts intact. Rebuild both platforms after any native changes.

## Comments

- In `play.L5wlax` the Adventure fork says “Your CPU partner follows your choice.” after a trained Falco opener. The grid can display “PRO” alongside “CPU PARTNER”. Rules says every CPU follows the selected style, even though P2's trained input is independent of it. `play.hZdrm7` captured a Pro Sheik label with the previous Falco door right after the game reported the new selection. `play.jYAbqv` shows the correct Sheik name with the shared Zelda art. `play.4hjTI9` shows a matching Yoshi choice on return. Check whether this is a transitional frame before changing any native selection behavior.

- The isolated pre-change Doubles test (`play.FAVwDE`) selected Sheik. The first capture, two captures separated by at least 60 rendered frames of game progress, and the 4:3 view all showed the correct CP coin and Sheik name beside the Pro Sheik label. The base game shares Zelda's portrait with Sheik. A capture can catch a coin in motion, so the test now waits for game frame markers. No delay was added to the game. The native CP coin, portrait and red door tabs are unchanged. Read the team heading for the actual color.
- `tests/results.cpp` first failed at the named partner in a fork. `tests/roster_prompt.cpp` first failed at the trained level explanation and then lacked a shared applied label. Added the named Solo message, a single grid and summary label using the applied setting, and independent level and rival details in Rules using the draft. Both tests pass, including unchanged ordinary and co-op prompts.
- Settings recorded the previous numbered level for Pro. Now the line says `level Pro`. The report test initially failed for all three Pro stage pools and numbered Home mix. Both settings formats and Home mix parse correctly. `PYTHONPATH=tests:tools python3 -m unittest test_playtest_report test_records` passed 28 tests.
- Rebuilt the matching Linux host and Windows ZIP with stamp `4bb16f1b832a6376c7231dca`. Checked the catalog and six policies, local preflight, ZIP contents and the recovery pair's checksums.

- `COOP_TEST_PLUS=112 COOP_TEST_BATTLE_INPUTS=1 COOP_TEST_ADAPTIVE=1 python3 tools/arena_window.py fight-solo` changed Falco to Luigi on the grid (`play.7efa3A`). The applied level logged Pro. At 1152×648 and 864×648 the gold marker, partner label and 18f timing were legible separately from the two 22f opponents. The two Luigi slots produced 120 and 134 distinct inputs on the first attempt. Both openings and retries with P1 keyboard attacks matched 3,818 and 7,408 recorded states and confirmed controls. No career credit. The rebuilt checkout passed `make -s test` including 181 Python tests, plus controller, room and desktop checks and the 27,216 presets in each mode.

- Repeated with `SELECT=doubles` (`play.ofho3x`). The applied setting named a Pro partner in the host log, and the native roster reported P2 Sheik. After the coin moved, both menu sizes matched the Sheik nameplate, Pro Sheik label and coin on the shared portrait. Fresh and retry recordings both had Dr. Mario and Sheik on green (team 2, costumes 3 and 3). All 6,143 and 7,066 fighter states and confirmed inputs matched. P2 used the 18f model while the other Sheik used 22f. The stock door tabs remained red. See the [guide](../../../docs/pro-ai.md#solo-partner).

- `SELECT=doubles COOP_TEST_PARTNER=1 python3 tools/arena_window.py reselect` switched to Pro from level 7, selected Yoshi and started a fight in `play.Y8bHTc`. The wide level hint and narrower partner row explained the timing, opponent style and installed models. After quit, a fresh room `play.xt9DHD` kept Pro Yoshi with a new P1 fighter and verified his actual model started again on P2.

- Replayed `COOP_TEST_PRO_FORK=trial python3 tools/arena_window.py solo` on `4bb16f1b832a6376c7231dca` (`play.J0Kjk8`) with normal starting damage. After three continues the live Adventure fork correctly showed “Pro Falco follows your choice.” Entered Trial at 0% and 47%. Falco, Luigi and Sheik had distinct controls and all 20 completed rival restart windows retained inputs. The two clients agreed on all 7,463 fight-two states, controls and scores. Software display, virtual keyboard, no live desktop.
