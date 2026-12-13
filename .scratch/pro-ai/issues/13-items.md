# Give the Solo partner the stage objects the models expect

Status: ready-for-agent
Blocked by: 12

## Acceptance checks

Forward current Slippi item observations to the trained Solo partner for the same frame as the fighters. Match the standard controller's spawn IDs, state, position and item limit. Omit stale, truncated and unusable samples. Leave human and regular CPU controls, Sanctuary, scores, game rules, stage list and item spawns unchanged. Demonstrate both a projectile and an encounter with item drops enabled, using actual recordings. Rebuild both platforms.

## Comments

- Every checked policy has the 15 item slots. The existing rival controller reads them. The Solo controller populates none. The Ice Climbers trial had 146 and 28 item events with stage drops off. All five supported stages already use either the sampled frame for the moving cloud or fixed data. Fountain is outside this stage list.
