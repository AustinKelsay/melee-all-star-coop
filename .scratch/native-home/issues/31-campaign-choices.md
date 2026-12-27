# Continue verified opening KOs and avoid carrying critical damage into a fight

Status: claimed
Blocked by: none

## Acceptance checks
- A short knockout on either side can advance the private campaign when both clients agree and the controller never sent an attack. Record the missing attack coverage. Keep standalone attack tests strict.
- The private player heals at triple-digit damage or with enough Hearts to heal before every remaining fight. Respect empty reserves, undamaged fighters and verified balances. Leave ordinary decisions to the player.
- Replay both Bowser endings and the saved Sanctuary decisions. Check a live campaign.

## Comments
- Series cEgvxU. Giant Bowser won on scene 3 of run 3. Bowser fell on scene 4 of run 4. The recordings ended at frames 197 and 221. Both raised No selected combat input recorded for P1. Run 5 saved at 113% with two Hearts.
- Reproduced the failures, then checked both original replay pairs, logged keys and confirmed results. The campaign accepts the first as a continue and the second as Sanctuary, both with attack_verified false. Standalone checks still reject both. Added tests for wrong inputs, omitted frames, missing stock loss, a finish before the pause and the first update boundary. Reports show the untested attack even on incomplete runs.
- The first prompt alone sometimes saved at 98% and spent a Heart at 40%. An alternate prompt also blocked on a 55% capture. The final private strategy limits the choices based on damage, reserves and fights remaining. On 11 archived Sanctuary images, live Mistral reported all 11 balances correctly. The strategy healed at 98%, 113% and 135% and saved at 36% and 40%. At 50–69%, or 70–99% with a single Heart and more fights to come, both actions remain available. Only the private player uses these cutoffs.
- Live verification used `make playtest PLAYTEST_ARGS="--checks campaign --live --record"`. Initial attempt 20261227T175258601239Z stopped on an ambiguous Pick instruction. Clarified hand movement and F. Attempts 20261227T175410980636Z and 20261227T175454751593Z captured the fighter screen after Rules opened. Both showed Rules in the later failure capture. Wait for two rendering checkpoints after the relevant marker for the preview, Rules, return and Sanctuary. Confirmed the capture condition against 13 recorded Sanctuary visits.
- Native tests and 406 Python tests passed with `PATH="$PWD/.local/remote-env/bin:$PATH" make -j3 test`. Evidence in .local/playtests/fixes31. No remote multiplayer, real controllers or human gameplay changes.
- Live run 20261227T175612724743Z, seed 3114857317. Fox beat Roy, saved at 55%, used two continues against Pichu and reached Game Over. All 10 local recordings matched. All 25 calls returned without timeouts. This run used the revised roster timing and both decision fixes. It captured the Sanctuary title card with the correct balance, prompting the final wait for playable room frames. That wait was checked offline. No opening KO or triple-digit rest occurred in the live run.
- Rechecked the 135% visit from 20261227T171211652022Z with the final code. Used live Mistral on the saved image, simulated the key taps and checked both clients' historical Sanctuary and next-fight recordings. The older vote preceded the second renderer checkpoint, so the replay harness supplied the pre-portal log and original screenshot separately. Verified heal, two Hearts down to one and a 0% start. This is a replay check, not another live game.
