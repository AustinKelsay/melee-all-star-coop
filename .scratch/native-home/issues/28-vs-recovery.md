# Show starting damage and correct the Solo player's fight decisions

Status: resolved
Blocked by: none

## Acceptance checks
- Explain Blitz and show actual starting damage on the VS screen without changing the goal, Heart count or Sanctuary carry.
- Protect recovery from attacks, aim toward the lip during charge and avoid falling under the stage.
- Keep model attention on the fighter meters and use local evidence to prevent attacks against distant opponents. Preserve full screenshots and private input isolation.

## Comments
- Build 487af0503b7b28ae60016211, series-s2Zwfr. Six of nine losses followed a missed up-special. Run two 07-fight read 60% for a 0% CPU. Run one 16-fight called an offscreen rival close. Run three showed 0% before a 60% Blitz start.
- The native VS test failed on the missing Blitz heading. The card now uses the game’s opening calculation for both players and keeps Sanctuary values unchanged. Rebuilt with `make engine-rooms PLAYTEST_AFTER_BUILD=0` on build c66155c9bc94e96c0624c3b7. The first standalone fixture used the fallback menu. Reran in an isolated virtual window with SANCTUARY=walk and Practice fight 2 on seed 1247808168. Inspected the Fox versus Kirby VS card at 1152×648 and 864×648 and checked the opening rule. The Sprint goal stayed visible. Evidence under .local/playtests/fixes28/arena/play.A3xfBu.
- The old controller failed charge direction, under-stage and vertical spacing cases. The private player now holds its aim through Fox and Falco’s charge and checks both axes before attacking. Compared archived charges, then verified actual inputs and touchdowns using both recordings. Fox returned horizontally from the left and Falco recovered vertically into a ledge grab and jumped back on. Two other long launches fell short. This is directional evidence on fresh seeds, not a recovery rate comparison.
- Live command `make playtest PLAYTEST_ARGS="--checks campaign --live --record"`. Run 20261227T165535967188Z stopped on a valid retry screenshot marked blocked. Tested an adjusted prompt on that frame and the six archived combat frames. All seven returned usable choices with both percentages correct. A pause control also exposed a jab with two unknown meters. Added a guard rejecting that reply and retained the prompt used for the completed run.
- Run 20261227T165840665253Z on Normal reached Game Over. Red Falco beat Mewtwo, healed from 55% to 0%, then faced Fox three times with both fighters starting at 60% as previewed. All 10 recordings matched. 23 model calls, zero timeouts, one late reply discarded. Checked the 13 accepted meter pairs against the images and replayed the replies through the final validator. Local highlights in .local/playtests/fixes28/fixes.mp4. No remote play, physical controllers or campaign victory tested.
- `PATH="$PWD/.local/remote-env/bin:$PATH" make -j3 test` passed native checks and 393 Python tests. No gameplay rules changed.
