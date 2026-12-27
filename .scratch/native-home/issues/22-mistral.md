# Let Mistral exercise Solo on a private screen

Status: resolved
Blocked by: 21

## Acceptance checks
- Start at Home on a private display with fresh records. Keep live inference out of normal tests.
- Follow Solo through the roster, outfit selection, Rules, return and real combat. Only allow known game inputs and stop on lost focus, time or request limits.
- Save the frames, observations, actions and report locally. Confirm the selected fighter, outfit and played controls on both recordings before claiming a completed attempt.
- Document a repeatable command and verify both offline behavior and the configured model route where available.

## Comments
- Based on the WaW solo runner and its OpenCode tailnet-spark Mistral 5 Nano route. The earlier Last Heart window test followed a fixed path without a visual decision maker.
- Added make test-mistral as an explicit live target. The controller only accepts known actions, isolates the window and records, and verifies the game log and both replays. Each image request runs from a temporary directory with tools denied. Private captures, logs, recordings, model replies and the report stay in .local/mistral.
- The initial tests failed on the missing module. Added regression coverage for action validation, capitalization, reply budgets, blocked actions, the post-fight branches, divergent replays and absent combat inputs. Passed make -j3 test including 356 Python tests on f960f1eb570e555be7f99205.
- Three early live runs ended incomplete. One had a malformed decision. A second revealed a capitalized Rules action and a blocked response with a color field. The third identified the correct outfit but expected combat on the roster. Split pressing Fight from choosing an attack. The controller pauses briefly after capturing the opening fight, resumes after the first tactic and discards late changes during combat.
- Passed make test-mistral PLAYTEST_ARGS="--scripted --record" with zero model calls. Passed make test-mistral PLAYTEST_ARGS="--record" using tailnet-spark/mistral-5-nano in 20261227T021252435659Z. Eight requests. Mistral requested a pick and the glove landed on Fox. Mistral advanced to color 2, opened and canceled Rules, read the same color and chose jab against Ness. The second tactic arrived after the loss and was discarded. Both local recordings agreed on the full state stream, inputs and outfit. They contained 130 P1 attack-button frames. Checked the screenshots through Continue and decoded all 1329 video frames using FFmpeg.
- Mistral interpreted G Change as the outfit switch on one screen and found the 1 / 2 Color hint ambiguous. The real controls are G to lift a coin and 1 or 2 to change outfits. Treat the observations as leads. This was a guided local Solo opener with software rendering, virtual inputs and silent video. No live win, full Run, physical pad, audio or remote play tested.
