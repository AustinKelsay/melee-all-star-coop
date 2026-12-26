# Give the campaign a visual identity across the Run

Status: resolved
Blocked by: 16

## Player outcome
Players can see where they are, what is selected and what each input does, from Home to the end of a Run.

## Acceptance checks
- Start Solo, enter the roster and open Rules. No fighter heads or team labels should peek out of the editor.
- Compare the rendered Home, settings, collection, code entry, lobby, roster, HUD, pause, sanctuary and results at game size. Check readable labels, focus and spacing at both render scales.

## Comments
- First visual check failed. The top 126 pixels of Rules still showed the roster in game-rules.png. Other baseline captures under .local/ui17/before showed identical title strips and tight single-line records.
- Rebuilt the campaign drawing pass around a faceted Heart, gradient rails, group and screen headings, controller keycaps, aligned records, sky samples and model lighting backdrops. Kept the 640 by 480 game coordinate space, existing font atlas and live mesh data. No change to game rules, source textures or saved Runs.
- The Xvfb test originally sampled the map or roster ahead of the presented frame. The unchanged portrait band failed the visual check. The test now waits for the roster to return, checks that Rules covers the band, then checks that Apply restores the portraits.
- A slow pause rehearsal repeatedly lost a confirmed restart during the native no-contest transition. The log in .local/ui17/restart-wd3yeose showed a match exit followed by a resume instead of a second roster. Latch the native VS outcome in a reserved page field. The input retry timer now applies only before the engine accepts the exit. Confirmed both destinations with the same seed in .local/ui17/exit-check-1g6dm6dc.
- Final build 09c25c8635e01ea4c72c31d0 passed make engine-rooms, make build/last-heart-home, make -j3 test test-classic-room test-pads test-desktop-pads (348 Python tests), make native-portable, make native-preflight, make native-kit and tools/native/check-kit.sh.
- COOP_GAME_MENU=1 make test-home-window and isolated tests/home_window.py with COOP_TEST_PAUSE=1 and COOP_TEST_CONTINUOUS=1 passed. Checked Solo and Couch fighter select, map, rule edits, pause, restart, Quit, small-window navigation, Practice results and a second player resuming. Earlier passes covered the Run Library, settings, codes, recorded history and online room recovery with two local clients. Partial Roguelike rehearsal covered route voting, the shop, upgrades and Sanctuary before the test runner stopped. No claim of a full campaign clear.
- Guest captures showed ping over the section title. Reserved separate space, then repeated COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_OBJECTS=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native on d40f5adc6b9b0b3b08f94dcc before the local pause fix. Passed on a simulated regional link with 323 rollbacks, 59 inside Sanctuary, deepest seven frames. Verified the new guest headings in .local/arena/native.iqtgibpy. No real remote player, native Windows desktop, hardware pad or audio test.
- A game capture of the finale recap showed the best score and Heart outcome missing. The recap now uses explicit tab delimiters around the six fields so internal spaces stay in the goal description. The first Continue recap now shows both Last and Best. Increased the capture hold to include the presented frame.
- Inspected the live Linux game child at 2536 by 1390 and confirmed EFB x3, including controller prompts. The desktop shortcut process lost its parent window when the command finished. Verified the orphan was still at Home, retired only that launch and ran the same desktop executable in a transient user service. The resulting capture is .local/ui17/desktop.png. Saved 28 before and after pairs from the iterations under .local/ui17/screens. The isolated 3x screen tour was interrupted after Home, collection and medals. Remaining game screens were inspected using the software rehearsal captures.
- SANCTUARY=walk COOP_CAPTURE=1 COOP_TEST_LOSE=1 python3 tools/arena_window.py encore with an isolated records root passed both fights, Continue, withdrawal, retry and replay comparison on the final build. Inspected both recap captures in .local/ui17/score.T9GskG. The retry retained the best score, attempts and Heart column.
