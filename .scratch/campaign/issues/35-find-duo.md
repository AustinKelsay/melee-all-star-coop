# Jump to a named team in the route guide

Status: resolved

Blocked by: 29, 34

## Acceptance checks

Use A while holding the guide (F on a local keyboard, J for shared P2). Verify at fighter select, on the Sanctuary roster and map, and in the optional ballot map. Follow real labels and wrap, including a 25-fight route. Never jump from a held button, confuse the other player with the owner, or pass a scouting press into ready or healing. Check Solo and the guest role. Include the final recap and live native HUD from ticket 34 in the integrated window checks.

## Comments

- A failing ballot navigation check and guide ownership test came first. The shortcut scans the actual named opponents. A held A cannot repeat and the roster begins the search with the next playable fight. Shuffle has no shortcut. No wire settings or campaign mutations.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed, including every length, both owners, a 25-fight guide with irregular team placement, and the 3,888 invitation combinations. Extended `make test-pads` to check both L and R plus A, Z plus A and X plus A on simulated GameCube port 4, with Shuffle and Themed. The guide suppresses attacks and movement until release. Host preflight and Windows ZIP check passed on bb8b955dd139233fdb80f18c. All 144 sampled route outputs still match the pre-HUD build.
- `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 COOP_TEST_MILESTONE=1 tools/native/wine.sh native` passed. The Windows guest under Wine reached fight 6 from fight 3 in the lobby, then found Balloon Club from the first roster. The host stayed in Rest, no vote was sent, and three Hearts remained. Both clients displayed the team and level beside the link status in actual combat. 524 simulated drops, 1,692 rollbacks including 54 in Rest, seven frames deepest. The paired recordings, confirmations, scores and fight codes agreed. Still one physical machine.
- `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py full` passed with a private window recorder. P2 jumped from the roster to fight 6 and back to fight 3, preserving the last Heart until agreement. Both clients finished Hard Encore after a continue. `python3 tools/full_classic.py PATH_TO_TEST` passed for all 14 paired scenes. Verified the named team rows and two attempts on the final row. The 13-second silent P2-Scout.mp4 and native screenshots are in ignored dist/Playable-Sanctuary/Team-Fights. This is assisted Practice.
- `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 SANCTUARY=walk python3 tools/arena_window.py setup` passed in Solo. Scouted fight 6 at select and fight 3 at Rest. The level 8 CPU kept 52% after P1 fell. Returning from the guide preserved the heal, then undo and the crouch selection worked. Both replays opened fight two at 0% and 52% with two Hearts. Keyboard on an isolated display.
