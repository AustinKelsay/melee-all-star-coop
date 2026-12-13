# Label CPU stocks and credited player KOs correctly

Status: resolved
Blocked by: 15

## Acceptance checks

Use the existing confirmed totals. The banner should describe the number of enemy stocks lost, not suggest that every stock was a credited KO. Keep the player columns, multi-stock and retry accounting, and the victory, failure and practice flows. Use the correct singular and plural. Check that the text fits on actual results at both window sizes.

## Comments

The winning screen from play.d5DWzv showed 5 and 9 KOs but the lower line said 16 team KOs. The recorded line reports 16 CPU outs. A credited KO and an enemy stock lost can differ, including when a rival falls without either player getting credit. The existing guide describes this difference. The score calculation is correct.
- The previous play.d5DWzv result showed 16 team KOs next to individual counts of 5 and 9, confirmed by `tesseract .local/arena/play.d5DWzv/victory-restored.png stdout --psm 11`, visual inspection and the scene 15 score log. `make build/test-results && build/test-results` failed on that example before changing the label and passed with the new wording. Cases include zero, one, multiple, incomplete and uncredited losses. `build/test-score` passed. The game still counts every confirmed CPU stock loss and attributes KOs only where it has credit.
- The Wine rematch also showed `Keep 0 Hearts` after running out. A failing retry text check now passes for both empty and positive counts in all three modes, with retained coins and gear shown on the same line. The practice-only reminder is unchanged. The play guide now distinguishes a continue from a new Run.
- Linux `JOBS=5 tools/arena/build.sh` and `UV_OFFLINE=1 make native-preflight` passed. `UV_OFFLINE=1 JOBS=4 make native-portable` passed for `f2108f0b4b9f63e6828fa895`. ZIP SHA-256 `9999f6ff624fcec8e108b8905a376b6104d7a0b700a317d62a1e4a4842528cc6`. `make -j3 test test-pads test-classic-room test-desktop-pads test-journey-presets test-classic-presets` passed, including the unchanged scoring checks, virtual input cases and 7,776 presets for each mode.
- `COOP_TEST_AUDIO=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py full` (play.DtUpCd) passed seven Hard Classic fights, six portals and the Encore retry. Saw one continue with no Hearts, then 10 and 7 player KOs alongside 17 rival stocks lost. Inspected the compact scoreboard. The final pair had three stocks and the first defeat took two of them. The next attempt started at 0% for both teammates and took all three.
- `COOP_TEST_JOURNEY=roguelike COOP_TEST_ELITE=1 COOP_TEST_MENU_RELEASE=1 COOP_TEST_POOR=1 COOP_TEST_AUDIO=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py boss-easy` passed (play.M8V1nB). Reproduced exactly 5 credited to P1 and 9 credited to P2 with the correct 16 rival stocks lost. The reminder and no-Hearts retry message fit at 4:3 and widescreen. Two continues, six rooms, a clear and a fresh wallet on the next seed. These checks used accelerated Practice in two isolated client pairs with scripted inputs and `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 SANCTUARY=walk`. Human timing and hardware are still untested.
