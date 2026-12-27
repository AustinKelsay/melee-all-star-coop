# Find regressions and unnecessary UI in repeatable local sessions

Status: resolved
Blocked by: 22

## Acceptance checks
- Give the player a goal without hints or scripted navigation. Check outcomes independently and retain stuck attempts.
- Replay local scenarios after an engine build without requiring a model.
- Inspect the reachable local screens for confusing controls, unnecessary steps, outdated cues and visual defects. Compare compact and wide views with a separately chosen reference.
- Repeat opening fights with different choices, put a limit on each try and keep failures.
- Provide a single report with severity, prior occurrence, reproduction steps, screenshots and missing coverage.

## Comments
- Starting point 63636c1 and build f960f1eb570e555be7f99205. Prior player saw G Change as an outfit switch. The guided runner answered its own navigation questions. Saved the original run and fresh window check under .local/playtests/before-63636c1.
- Added blind navigation, a post-build regression gate, two-size screenshot review with optional Mistral critique, explicit reference comparison, repeated fights and local Markdown/JSON reports. Usage and limits in docs/playtests.md.
- Ran make -j3 test with the local launcher environment. Native tests and 371 Python tests passed. Ran make playtest with --checks offline soak --attempts 3 --reference reference. All nine local checks passed. Two extra fights finished and the third timed out while the player swung from one spot. Added movement and periodic evidence. A fresh scripted variant 2 opener passed with a different roll. A separate --checks soak --attempts 3 --record passed all three attempts with matching replay pairs.
- Compared two same-build tours with --review and --reference. All 36 pairs were within thresholds after waiting for Rules to settle. No approved reference was set. The live audit covered 28/36 original frames. Two batches failed. Confirmed the sky cycling action has no effect with just one unlocked sky.
- Mistral reached the trophy viewer blind in six inputs. Hard, partner and green timed out waiting for inference. Separated the scripted partner fixture from blind play and added checks for missing evidence. Tested bounded retry with fixtures. Ran components separately, without a full live repeated-fight run, remote players, or rebuilding the engine. See .local/playtests/Playtest-results.md.
