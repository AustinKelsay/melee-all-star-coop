# Recover near the ledge and heal before a boss in private Solo tests

Status: resolved
Blocked by: none

## Acceptance checks

- Check both sides of the recorded Battlefield falls. Avoid steering underneath the ledge, while preserving jump height, shallow returns and long recovery options.
- Spend the final Heart at high damage before a Solo boss. Preserve low-damage saves and the ordinary decision range.
- Check paired replays and independently verify Heart carryover. Separate arranged and live results.

## Comments

- Baseline 3c12940, U8Ey8P. Fox and Falco launched outward from under Battlefield. Falco saved at 82% before Samus with no continues and lost at 116%.
- Reproduced both falls in Player.burst tests on the recorded side and its mirror. Compared both controllers on the U8Ey8P traces. Fox requested a neutral jump at frame 3339 and braked inward drift at 3354. Falco requested Up-B at 930 instead of 945. Of the 18 recovered Up-B attempts, 17 had identical inputs in the sampled window. The other changed one decision a frame before the recorded charge. These comparisons measure decisions only.
- Added a pre-boss test with retries and a single Heart. Reused the private player's 70% threshold. The fight number determines a boss even after a continue. An ordinary fight at 82% with one Heart still offers both choices.
- Disposable local rehearsals under .local/playtests/fixes34-d7yqSV with two private clients. In trial/ the first two opponents began at 300% and the second Sanctuary began at 82% with one Heart. Scripted the setup and used live Mistral for that decision. Both seeds 3675054237 and 4157146884 confirmed healing, zero Hearts left and a 0% boss start. The first screenshot caught the old damage. Reproduced the delayed meter in a test and changed capture to wait for the rendered zero. Verified the new screenshot and Marth start visually on the second seed.
- PATH="$PWD/.local/remote-env/bin:$PATH" make -j3 test passed the native suite and 418 Python tests, including the capture change.
- Ran the controller in disposable Battlefield builds with a level 1 opponent. Scripted the approaches, handed control to Player.burst and compared both clients' Encounter-001 replays. Three short Fox jumps, three distant Fox Up-B returns, one close Fox Up-B and three close Falco returns all grounded with the stock intact. Falco took a hit during his third charge and recovered again. Timed roster inputs were unreliable, so the final Falco fixture pinned fighter 20 at selection. The drills ended with a deliberate walk-off to close the replays. See paired-drills.json and battlefield-and-heart.mp4 in the same evidence directory. No recreation of the exact freeze in a running game.
- make playtest PLAYTEST_ARGS="--checks campaign --live --record" passed with two local clients, build 62041b318f7fd40b692cf572, seed 96688933, session 20261228T071522950830Z. All 22 replay files matched. All 37 Mistral requests succeeded. Fox cleared four fights including Donkey Kong on the last retry, then lost at 118% to Mr. Game & Watch. All three losses crossed the boundary during knockback. Eight Up-B returns landed and one crossed back over the stage just as the fight ended. No repeat of the underside miss.
- The live Run started before the screenshot adjustment. The 138% heal image still showed 123% during the countdown. Both heals carried 0% into the next fight. No last-Heart decision before a boss occurred naturally in this Run. The separate trial/hud rehearsal covers that decision and the updated capture. No public matchmaking or remote players.
