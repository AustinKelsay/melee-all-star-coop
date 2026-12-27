# Make difficulty, CPU partners and Solo colors discoverable

Status: resolved
Blocked by: 24

## Acceptance checks
- Solo shows the current difficulty and partner at fighter select. Both are on the opening Rules page. Apply and cancel work, including editing teammate and strength.
- Pick a fighter, see how to cycle outfits and repick, and verify the outfit in a fight. Team play keeps its team color controls.
- Inspect both viewport sizes. Repeat the blind goals with the existing limits.

## Comments
- Baseline ebf3997, build 5734d8d929e2649d22e2e7cf. Saved local tour 20261227T025208105571Z and opener 20261227T025604096232Z. Blind history in 20261227T024848279128Z and 20261227T025208562559Z.
- Native rules and setup tests first failed on the old placement. Moved the Solo partner mode from Team & Options to the first page beside Difficulty. The second page starts on the teammate fighter or solo scaling. Updated input fixtures, labels and controls. Previewed the fighter’s own palette and named matched colors from the engine's team lookup. The selected outfit and Repick are separate.
- Initial build b790bf494a89dd9ac0c95a07 passed a tour at 1152×648 and 800×600. A new cover clipped the hand. Changed the Solo scene to hide only the original player-type icon. The settings rehearsal still expected pressing confirm with one sky to write a preference. Updated it for issue 24. In the first color trial, lifting the coin and picking again moved the fighter selection to Ganondorf. Both recordings confirmed that new pick.
- Build f8a3e1ca8f31f4e14601edab passed make playtest with --checks settings, including Hard, CPU, Young Link and level 8. An isolated Solo fight picked Fox, changed to green, canceled Rules and started without lifting the coin. Both replays gave fighter 2 and zero-based costume 3. Blind --checks hard partner green --live with the original 14-decision limit passed Hard. The other goals hit the limit. 38 requests, no timeouts.
- Rebuilt with make engine-rooms PLAYTEST_AFTER_BUILD=0 after clarifying movement, value edits and partner labels. Final native build 741677c577fafae543cdaa89. make -j3 test passed the native tests and 374 Python tests with the launcher environment on PATH. Private virtual controls only. No physical controller, second machine or packaged build tested.
- Final isolated Solo sessions at 1152×648 and 800×600 confirmed both green Fox and a CPU partner in combat. Both replay headers showed fighter 2 with costume 3 for green Fox, and fighters 20 and 21 with CPU slot 2 on the same team for the doubles game. Final --checks hard partner green --live had 36 replies with no timeouts. Hard passed in eight inputs. The player applied CPU and returned to fighter select but did not launch a team fight or reach green Fox within 14 inputs per goal. Evidence in .local/playtests/solo25/results.md.
