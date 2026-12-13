# Distinguish a saved Heart from an empty supply in the recap

Status: resolved
Blocked by: 08

## Acceptance checks

For all three campaigns, show Saved only when the players kept an available Heart. Show No Hearts when none were available. Keep the actual recipient for a heal and the dash on a lost or final fight. Count the confirmed choice after any rewards or shop changes. Verify splits, continues, a fresh Run, and both recap sizes. No change to damage, balance or credit.

## Comments

In the 13-fight Adventure rehearsal play.RUn8Kj, the logs for Sanctuary visits 8, 9 and 11 show zero Hearts on entry and exit. The victory recap shows Saved for all three fights. The recap currently treats the default no-heal choice as a decision to save even when a Heart was impossible.

### Confirmed and unconfirmed exits

- `make -s build/test-recap && build/test-recap` initially failed on the third Rest after spending both Hearts. The same commands pass with the supply captured just before spending on a confirmed exit. Earlier, split, lost, single-fight and final rows have no recorded exit. Verified both recipients, a retry, a restart, goal and Heart Seed rewards, and a Spare Heart bought at the last shop.
- `make -j3 test test-pads test-classic-room test-desktop-pads test-journey-presets test-classic-presets` passed, including 109 Python cases, 600 Adventure Runs and 7,776 presets in each campaign. `JOBS=5 tools/arena/build.sh`, `UV_OFFLINE=1 make native-preflight` and `UV_OFFLINE=1 JOBS=4 make native-portable` passed for `1220bee59a1b16c498dfcf90`.
- A local C++ public Run driver in `.local/verify-recap-09` compared against ebda0f5. `cmp` matched all 654,000 progression rows across 18,000 Runs in all modes and lengths, including damage, coins, gear, ballot, phase, cleared fights and Heart balances. Across 252,000 exits, the labels matched the confirmed supply and decision in 66,725 empty, 61,706 saved, 61,504 Heal P1 and 62,065 Heal P2 cases. Recompiled tests/recap, adventure, roguelike and that driver with `-D_GLIBCXX_ASSERTIONS -fsanitize=address,undefined -fno-sanitize-recover=all`. All passed, with identical progression rows.
- The local screen check `python3 .local/verify-recap-09/read_screen.py play.RUn8Kj review` read the old page's Heart column with Tesseract. Both game logs agreed. The displayed text failed the comparison on fights 8, 9 and 11 as expected.
- Private window rehearsals used `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 SANCTUARY=walk`. `COOP_TEST_JOURNEY=roguelike COOP_TEST_ELITE=1 COOP_TEST_POOR=1 COOP_TEST_AUDIO=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py boss-easy` cleared seven fights with two retries and restarted on seed 33812 (play.hdycGp). Both game logs and both 1152 × 648 and 864 × 648 captures showed Heal P1 twice and No Hearts four times. Checked the dash on the finale. Verified the P1 digit at pixel scale after an initial OCR misread. A 50% threshold read both sizes correctly and still caught the old regression.
- `python3 tools/arena_window.py clear` passed (play.EZNtwI). The Classic finale recap showed a single win, no earlier battles and a dash for the Heart. Both teammates had to confirm the restart. Fight 1 of seed 33812 started with two Hearts and there was no career credit.
- `COOP_TEST_JOURNEY=adventure COOP_TEST_AUDIO=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py standard` passed (play.ItZCDr). Reproduced all 13 fights, 12 rooms, both logs and the original empty supply at fights 8, 9 and 11. Both recap sizes now say No Hearts there and Heal P1 at 10 and 12 after the Trial prizes. Confirmed the dash on 13, all 12 music returns and a fresh fork on seed 33812. These were scripted, assisted runs on one Linux computer, with no physical controller, real speakers or remote players.
