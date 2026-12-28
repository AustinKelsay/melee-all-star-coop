# Find regressions in The Last Heart

Use a prepared Linux checkout. The tests run in disposable Xvfb windows with virtual controllers and separate records. The local stage, character and UI captures stay under the ignored `.local/playtests/` directory.

## Choose a check

| What you want to know | Command |
|---|---|
| Did a rebuild break the game? | `make playtest` |
| Can a new player find trophies? | `make playtest PLAYTEST_ARGS="--live --checks trophies"` |
| Can a new player use Solo? | `make playtest PLAYTEST_ARGS="--live --checks hard partner green"` |
| Does the UI still fit on both screens? | `make playtest PLAYTEST_ARGS="--checks tour"` |
| What would Mistral simplify? | `make playtest PLAYTEST_ARGS="--checks tour --live --audit"` |
| Do repeated fights hold up? | `make playtest PLAYTEST_ARGS="--checks soak --attempts 12 --record"` |
| Can Mistral play repeated fights? | `make playtest PLAYTEST_ARGS="--checks soak --live --attempts 3 --record"` |
| Can Mistral play through Sanctuary and retry losses? | `make playtest PLAYTEST_ARGS="--checks campaign --live --record"` |
| Run the standard suite with Mistral | `make test-mistral-all` |

Each command prints a session directory. Open **report.md** first. The report links to each screenshot, control trace when available, reproduction command and any video. **summary.json** holds the same evidence for tools. Repeating a route can roll new opponents. Use the recorded seed and inputs to investigate a specific match.

## What counts as evidence

- **Blind goals** start from a fresh Home. Mistral sees the current frame, goal, available physical keys and up to eight previous keys. It gets no walkthrough, current game state or suggested move. The runner checks the trophy screen and loaded model, an applied Hard setting, or both completed recordings for green Fox or a CPU teammate. After combat starts it deliberately moves P1 left to finish the stock and check the recordings. A blind check tests navigation, not fighting skill.
- **Regression checks** use reliable, scripted inputs. `make engine-rooms` runs the offline gate on a prepared machine. The gate exercises room logic, Solo and CPU settings, Practice color and loss, returning to Couch, pause/resume, restart and quit, a Heart pickup, split vote, undo, portal, an assisted victory, and retry. The Heart and victory rehearsals have arranged starting conditions. They do not prove a full campaign win. Without the local launcher environment or disc, the build runs the offline room tests only. Use `PLAYTEST_AFTER_BUILD=0` for a build-only iteration. `make playtest` adds the Run Library and both sizes of the screen tour.
- **UI review** groups related captures and asks Mistral for visible evidence of redundant steps, duplicates, misleading or obsolete cues, overlap, blur, spacing or distortion. Treat each note as a lead. The tour also changes Items and restores it while the same row is focused. The library check verifies a real volume change. The tour stops before connecting to any room. It does not cover guest-only UI or every possible unlock.
- **Visual comparison** checks the same 18 views at 1152×648 and 800×600. Each view is compared at its own size. The test ignores selected moving regions and seed labels. It flags more than 3% changed samples or a drop of more than 20% in sharp edges. These are review thresholds. Animation, random opponents and font rendering can change the numbers. Compare the actual images before calling it a bug.
- **Repeated fights** rotate Normal, Hard and Easy, glove movements and preferred attacks. With live play, Mistral chooses the color direction and tactics. The private controller uses both fighters’ positions from the same local replay frame to steer and attempt recovery. It checks horizontal and vertical separation before attacking. For Fox and Falco it holds a direction through the up-special charge, adjusting if the fighter touches down. A narrow fallback boundary is used for unfamiliar stages. The reported P1 and CPU percentages are Mistral’s readings of the bottom meters. Check the original screenshot when a reading looks wrong. The report lists recorded movement and attack inputs separately. Directional recovery specials cannot establish a requested offensive special. Input counts measure held frames, not hits or successful recoveries. Each opening fight has fresh records, a pause for the opening decision and a check of both replay streams. A loss can pass. The runner flags missing combat progress after 25 seconds, distinguishes an inference timeout and retains failures when another attempt succeeds.

## Attempt a Classic Run

Choose `--checks campaign` explicitly. The standard suite (`--checks all`) skips this longer test. Leave off `--live` to use scripted choices with no model calls.

On return from Rules, the live player reads the fraction after **Color** and ignores the boxed key labels. In Sanctuary it reports the top-left Heart balance before pickup, separately from the bonus banner. The runner checks that count against the confirmed visit on both clients. A mismatch gets one more look, then stops the test before pickup or portal movement.

The controller holds shield from the countdown through the opening screenshot once GO clears. **Shield input frame** is the first frame at or after zero with a recorded shield input. A grab can still get through. It releases shield before pausing for the first decision. The replay still needs an attack unless the opening KO check applies.

The controller estimates drift from consecutive position samples and turns inward before a chase or aerial would carry it past the ledge. Fox and Falco jump straight up near the ledge or push outward if they are drifting underneath it. They retry jumps after hitstun or a freeze. On a fast descent with no jump left, they start up-special before falling past the ledge and aim during the charge. They hold the stick until the aim changes, the charge ends or the fight finishes. The combat stall check stays active while aiming. With his last jump already in progress, Falco tries a side special from high and far outside the ledge. He holds inward through the move to avoid shortening it. On a low recovery within diagonal range, they aim up-special above the ledge from the start of the charge. A launch beyond recovery range can still end the stock.

When Target Rush appears, the controller follows the live targets from left to right, jumping for high ones. After a clear or expiry it returns to the Heart. Both clients must report the same result and balance before Mistral reads the counter. The report separates the bonus from any subsequent healing. Check the targets capture, the Sanctuary screenshot and the next fight's starting damage.

The campaign can continue after an opening KO before frame 480 if the controller never sent an attack. Both clients must agree on the replay, including the applied inputs and the last stock loss. The report marks **Opening KO · attack untested**. A missing requested attack, a wrong attack or a longer fight without one still fails. Standalone combat checks always require a requested attack.

The private Solo player saves at zero damage or with no Hearts. Otherwise it heals at 100% or above, or when there is a Heart for every remaining fight. With fewer Hearts than fights, it saves below 50% and heals from 70% with a spare Heart or before a boss. In the seven-fight Solo test, fights 3 and 6 are bosses even after retries. Mistral chooses in the other cases. The campaign records the available actions in `heart_choices` and checks the visible balance before either action. After a pickup, the tester waits for the damage meter to reach zero before taking the healed screenshot. These thresholds apply only to this test player.

The player starts a fresh seven-fight Solo Run on Normal. With `--live`, Mistral chooses an opening attack and gets up to three more looks at each fight, around 8, 20 and 40 seconds of game time. The controller keeps steering with the last choice while it captures screenshots, saves periodic checkpoints and waits for replies. In Sanctuary the model can spend a Heart or save it when P1 has damage and a Heart is available. The controller handles pickup and walks right until the local game accepts the portal, with limits of 480 game frames and 35 seconds. Both clients must then confirm the exit. After a loss the player selects Retry Fight while continues remain.

Check **report.md** for the opponent, attempts, Heart use and damage carried forward. Both local recordings must agree on the fighter, outfit, states and inputs. The test checks portal exits, the next fight’s starting damage and Heart count, and the matchup on a retry. Victory and Game Over are both valid endings. A blocked screen, missing replay, mismatch or expired budget leaves the test incomplete. The videos and recordings stay separate from your Career.

A campaign defaults to 60 decisions and 1,800 seconds. Use `--seconds` up to 3,600 for a slow machine. A smaller `--decisions` budget can stop an attempt early. Rebuild a report from the saved evidence with `make playtest PLAYTEST_ARGS="--review SESSION"`.

## Compare against a reviewed tour

First run a tour and inspect the screenshots. Substitute its directory name for SESSION in the following commands.

```sh
make playtest PLAYTEST_ARGS="--approve SESSION"
make playtest PLAYTEST_ARGS="--checks tour"
```

Approval updates a local reference pointer. No run approves itself. Keep the reference directory. To compare once without changing that pointer, use `--checks tour --reference SESSION`. With no reference, the report says the pixel comparison was skipped.

## Limits and review

The live targets use the [same private OpenCode Mistral route](play.md#let-mistral-test-solo) as the guided player. Only opt in when the game screenshots can be shared with that configured provider. The runner calls the configured chat endpoint directly without agent sessions or tools. It disables extended reasoning and caps replies at 192 tokens for a key decision and 512 for an audit group. Model input images are compressed. Inspect the original PNGs for sharpness. Routine tests and rebuilds make no model calls.

`--attempts` defaults to 3, up to 100. `--decisions` defaults to 14 per live play session, including retries. `--seconds` defaults to 240 per player session. Regression fixtures use their own timeouts. `--record` adds silent FFmpeg video to blind, repeated and campaign attempts. A long suite can take considerable time and disk space.

The report shows request counts, timeouts, median time and slowest response. Each live case and the audit directory keep an `inference.jsonl` log with frame names, durations, HTTP status and token counts when available. A navigation failure means the player could not finish the goal. An inference failure means the runner could not get a usable response.

The audit has a separate budget of 64 calls with up to four frames per call. Start small with `--audit-limit 2`. To resume an incomplete review without replaying the game, use the original session name.

```sh
make playtest PLAYTEST_ARGS="--review SESSION --live --audit --audit-limit 4"
```

Successful groups are reused. Missing checks and incomplete audit coverage return a nonzero status. Visual differences and model opinions alone are advisory. A finding is marked recurring when the same screen or scenario and category appeared before. This groups similar symptoms and does not establish a shared cause. A failure waiting for Mistral belongs to the test infrastructure.
