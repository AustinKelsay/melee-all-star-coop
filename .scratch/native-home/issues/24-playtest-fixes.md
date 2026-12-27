# Clearer Practice and sky controls, reliable screenshot decisions

Status: resolved
Blocked by: 23

## Acceptance checks
- Only offer sky cycling when another unlocked sky is available. Verify selection and return.
- Show the range that Practice can draw one fight from. Preserve the configured Run length and chosen fight.
- Verify screen labels match captures at both sizes.
- Diagnose the stalled private Mistral decisions, constrain each request, and repeat the three blind goals and failed screenshot groups.

## Comments
- Baseline da491b7, game f960f1eb570e555be7f99205. Screens in .local/playtests/reference/tour. The second tour started Career on the last visited tab. Prior timed-out calls continued in OpenCode after the CLI exited, some with tool calls. Two took over 105 seconds for under 51 output tokens.
- The records header now includes an unlocked count. The engine suppresses both the prompt and refresh action until two skies are available. Practice displays Fight Range with the actual 1 to 7, 13 or 25 bounds and says only one fight is played. Fixed the tour to return to Records after viewing Skies.
- The CLI timeout only stopped the caller. Archived OpenCode metadata shows two decisions spending over 6,400 tokens each on reasoning and several reviews using tools despite the per-call settings. Use the same configured private Mistral chat provider directly with no tools, no extended reasoning and caps of 192 and 512 tokens. Log request timings and separate inference errors from navigation.
- Built d73f964ca19efcc50b56dc69 via make engine-rooms PLAYTEST_AFTER_BUILD=0. Ran make playtest with --checks tour couch and a prior reference. Both checks passed. Inspected the four visual differences where the old compact tour mislabeled the tabs. Replayed the two previously failed audit groups on a copy. They completed in 3.37 and 3.58 seconds. A fresh --review with --live --audit covered 55/55 screenshots in 14 requests. Zero timeouts. Model critiques are advisory.
- The first retry of --live --checks hard partner green had two overlong observations and one stuck player. Shortened responses, preserved only keys in history and kept more image detail. Retested those goals plus trophies. 50 replies, no timeouts, median 1.03 s, max 2.28 s. Trophies passed. All three Solo goals reached the decision limit. Hard repeatedly tried the fighter-select Y shortcut on Home. Removed that premature prompt and kept the shortcut on fighter select.
- make -j3 test passed with the launcher environment on PATH, including native checks and 374 Python tests. The unlocked-sky boundary was tested with fixtures. No hardware controls, remote connections or packaged distribution tested.
- Rebuilt 5734d8d929e2649d22e2e7cf and reran --checks tour at both sizes. Compared with the corrected d73f964ca19efcc50b56dc69 tour. Inspected a 3.12% compact Medals difference. The same nine cards are visible with slightly different positions. The --checks hard soak --attempts 1 --live --record test returned all 21 requests. Hard got to fighter select but mistook HMN for difficulty. The guided player changed Fox's color and exited Rules, then reported being blocked while still focused on color selection. Kept the menu focus out of combat.
- The first guided retry stalled while looking for outfit controls before picking a fighter. Scoped focus to Home, roster, post-selection menus and combat. Added a regression test for both sides of the selection. Timings and screen links in .local/playtests/diagnose24/results.md.
- A second guided retry saw the Y Rules header but expected a selectable row. Clarified keyboard shortcuts in guided prompts and dropped automatic side objectives. Kept optional custom focus text after the pick. Replayed the three captured blocked prompts against the same model. All returned valid actions.
- Final make playtest with --checks soak --attempts 1 --live --record passed. Fox color 2, seed 1255669677, all three attack types recorded, loss, two matching replays. 11 calls with no timeouts, median 1.15 s, maximum 1.34 s. Re-ran make -j3 test, 374 Python tests plus the native checks passed.
