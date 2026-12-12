# Cross the deck boundary in Extended Classic

Status: resolved

Blocked by: 36

## Acceptance checks

Use the two existing local isolated Practice clients to play Easy seed 33811, check both sides of fight 13, confirm 26 then 24 unique opponents within their respective decks, eight nonrepeating named teams and all four recap pages. Confirm simultaneous bonus and named duo near the end. Keep gameplay and online settings unchanged. Leave time for the next scheduled pass.

## Comments

- Added the failing second-deck case before teaching the replay verifier to reset its uniqueness check at fight 14. A repeat in the same deck or a repeated named duo across the boundary still fails. Rechecked the previous Short and Standard recordings successfully.
- `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 timeout --foreground -s TERM 990s python3 tools/arena_window.py extended` completed naturally, including shutdown, on bb8b955dd139233fdb80f18c. Two isolated local clients, 25 wins, 24 portal exits, one continue on Across Time, seven of eight goals and twelve Hearts spent. Verified 26 unique opponents then 24 unique opponents in the second deck, eight distinct named teams and the Progressive AI switch at fight 13. Both seats carried 0% / 107% over the deck boundary. Double Voltage offered Cover Me at level 6 on fight 21 and awarded exactly one Heart from zero. The level 6 Across Time retry on fight 24 kept the stage and both opponents.
- `python3 tools/full_classic.py PATH_TO_TEST` independently passed all 50 paired recordings, including the final scores and bonus receipts. Reviewed the 13- and 24-win rosters and all four recap pages. Fight 24 shows one row with two tries. Stills are in ignored dist/Playable-Sanctuary/Team-Fights. This is assisted gameplay with 300% CPU starts and scripted local inputs, with no career credit. No changes to playable binaries, settings or invitation format.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed including 57 Python tests and 3,888 invite combinations. Matching fallback for this playable build is `make -C .local/fallback-a1581ae native-classic` and `dist/Last-Heart-Windows-a1581ae.zip`. Prior pair 23a38c9 remains available. Separate physical Windows multiplayer is still unverified.
