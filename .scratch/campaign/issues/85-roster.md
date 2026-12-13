# Simplify fighter selection and preview the rules before applying

Status: resolved
Blocked by: 77, 84

## Acceptance checks

Keep the roster and selections intact in Solo, couch and private play. Give each seat its current action. Emphasize Start when it works and keep combo shortcuts legible. Show the real practice opponents, stage and CPU level before applying. Show full Run Heart and continue counts from the actual rules. Preserve cancel, read-only invites, native inputs and the grid. Check both screen sizes, isolated fights and matching builds.

## Comments

The old team panel repeated Pick and Choose, then showed a fight number without opponents. The practice setting promised opponents after Apply. Rules repeated the mode above and below the portraits. The old linked Ready screen still offered a goal shortcut after the local choice was final.

The native roster now gives each player one action, with a yellow Fight or Ready prompt once their pick permits it. Rules previews the same seeded plan as Apply. The grid shares that preview. The initial couch capture showed that a hovering glove hid the selected fight and team after Apply. Limited the yellow fill to the Rules button. Checked that both values stay visible under the glove on the rebuilt Solo and paired screens.

- `make -j3 test test-pads test-classic-room test-classic-presets` passed, including 88 Python tests and 7,776 presets. Added a separate controller regression for previewing the Boss Duo from fight 6, canceling, reopening and applying fight 7 without prior wins. Reran `make test-pads` successfully.
- `JOBS=5 tools/arena/build.sh`, `UV_OFFLINE=1 JOBS=4 make native-portable`, `UV_OFFLINE=1 make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed for `2765f0a0e4ac21bf59754720`. Saved the previous pair in `.local/fallback-d37f251` and `dist/Last-Heart-Windows-d37f251.zip`.
- Used `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1` with disposable rooms. Native runs also used `COOP_TEST_ROSTER_RULES=1`. Inspected 4:3 and widescreen.
- Before the final highlight adjustment, `SELECT=doubles python3 tools/arena_window.py reselect` passed (play.JrwcoK, play.DUgE91). A new Solo room started with a different fighter and the original CPU. `SELECT=native python3 tools/arena_window.py fight-couch` passed (play.lTb6Vm). The live preview changed from fight 9 to 10. Both attempts matched the preview on Battlefield with level 7 enemies, the same picks and costumes and no credit.
- `SELECT=native COOP_TEST_CLASSIC=1 COOP_TEST_RULES=1 tools/native/wine.sh native-live` passed with a fresh ZIP extraction (native.jzvxwfqh). Both seats reviewed the invite without changing it. P2 locked and waited for P1. Both replays agreed through a simulated regional connection with 75 drops and 30 rollbacks.
- `python3 tools/arena_window.py game-select` passed (play.ZbitGj). Solo Direct stayed silent until input, accepted a new coin and partner, and played the previewed level 6 Boss Duo twice. Both attempts kept the same seed, stage, two-stock enemies and zero career credit.
- `python3 tools/arena_window.py setup` (play.oswhph) showed three Hearts and two continues for Normal 13 on the grid. The driver exited with signal 15 mid-fight. Resumed the remaining setup checks on that same private display using the recorded launch state. Both replays, settings, movement, score and transition to game 2 passed, then the test window closed.
- Scripted inputs and software rendering only. Physical controllers, speaker timing, real Windows hardware and a remote partner still require playtesting. No changes to the default selector, controls or balance.
