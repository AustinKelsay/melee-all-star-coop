# Show the named duo and bonus together in the playable Sanctuary

Status: resolved

Blocked by: 13, 14, 15, 29

## Acceptance checks

Seed 1, seven fights, Easy, Themed puts Across Time and Quick Clear on fight three. After two portal visits verify the advertised stage, opponents, level and objective against the fight. Check both sizes of the field display, the stock exception, empty Hearts and the regular case. No edits to matchmaking, roster generation, collision or rewards.

## Comments

- Verified the regression on installed build 296f358. The map knew about Quick Clear. The wide Sanctuary only showed Across Time and the narrow panel omitted both. The 4:3 window also placed the pickup rings about 50 pixels too high. The guide and both clients' recordings confirmed the correct stage, goal and pairing.
- Added a failing check for two independent labels and another for projection. Use the native 73:60 game viewport for world markers and a separate menu scale for the panels. The two render layouts now show the team, stage, level, goal terms and reward together. Encore marks the extra stock during the transition and in the room. Empty rooms omit pickup prompts.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed including the two new cases, 49 Python tests and the full preset sweep. Both hosts built. Preflight and portable checks passed at a3d88eae4dc9e0c6bcc3fff7.
- `COOP_TEST_SCOUT=1 COOP_CAPTURE=1 python3 tools/arena_window.py milestone` exercised three assisted wins with two portal saves. Inspected both maps and both field sizes. The game played Link and Young Link on Battlefield at level 3, beat the 45-second timer in 441 frames including countdown, and went from 2 Hearts to 3. The test passed its paired replay checks but was interrupted during shutdown. Rechecked both score totals separately. Stills are in ignored dist/Playable-Sanctuary/Scouting.
- A clean rerun of the milestone command passed through shutdown, including both recordings of the two rooms, all three fights and both score totals. This is a single-machine Practice without career credit. It does not establish a physical Windows or adapter result.
