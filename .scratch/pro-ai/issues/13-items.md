# Give the Solo partner the stage objects the models expect

Status: resolved
Blocked by: 12

## Acceptance checks

Forward current Slippi item observations to the trained Solo partner for the same frame as the fighters. Match the standard controller's spawn IDs, state, position and item limit. Omit stale, truncated and unusable samples. Leave human and regular CPU controls, Sanctuary, scores, game rules, stage list and item spawns unchanged. Demonstrate both a projectile and an encounter with item drops enabled, using actual recordings. Rebuild both platforms.

## Comments

- Every checked policy has the 15 item slots. The existing rival controller reads them. The Solo controller populates none. The Ice Climbers trial had 146 and 28 item events with stage drops off. All five supported stages already use either the sampled frame for the moving cloud or fixed data. Fountain is outside this stage list.

- The new `tests/partner.cpp` sample first failed at `last.item_count==1`. After connecting the item event to the trained Solo seat, the rebuilt fixture covers current, stale, oversized, nonfinite and truncated data plus retries. Both clean patch stacks applied and reverse-checked. Rebuilt Linux and the Windows ZIP, passed `make pro-ai-check` and isolated `make native-preflight`, and saved matching pair `ea9d3a30a24e9923a3c66023`.
- An instrumented local copy of `make solo ROUTE=first FIGHT=1 PARTNER=pro AI=adaptive ITEMS=curated` with virtual P1 movement and C-stick attacks ran twice in `play.QthUho`. Every active P2 input sample matched the corresponding items decoded independently from both Slippi recordings. Of 1,484 and 1,592 observations, 549 and 853 included objects and 935 and 739 were empty. All 1,751 objects matched in order, kind (0, 55 and 75), state, spawn ID and XY. Both attempts had a stage drop and projectiles. Peers matched 5,893 and 6,136 states and pads. The diagnostic trace is absent from both release binaries. This verifies model inputs, not item tactics or human feel.
