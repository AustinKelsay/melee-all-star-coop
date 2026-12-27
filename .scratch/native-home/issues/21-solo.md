# Pick a Solo outfit and go straight to the roster

Status: resolved
Blocked by: 20

## Acceptance checks
- Confirm Solo or Couch to pick fighters. Keep local rules in the roster, with online setup and fallback controls available.
- Cycle Solo outfits in both directions and check a preview, picked fighter, fight and replay. Keep team colors in doubles.
- Check that browsing Rules does not change the pick.

## Comments
- Both desktop sessions used native Home. Local mode confirmation opened a second setup menu before fighter select. Solo reset team_color each poll and the Teams loader replaced individual picks with team colors.
- Reproduced the second setup step and missing Solo color prompt with failing build/test-home and build/test-results assertions. In native Home, Solo and Couch go straight to the roster on confirm. Y edits Fight Rules there. Online hosting and the fallback desktop keep their setup. Removed the leftover RED team label on the empty Solo door.
- The C-stick or 1 / 2 cycles the current fighter's outfits while browsing or after placing a coin. Both seats apply the same outfit before the game records the match. Partner modes use shared team colors.
- Passed make -j3 test test-classic-room test-pads test-desktop-pads (348 Python checks, C++ tests, paired local rooms and virtual controllers). Updated a practice navigation test after removing the extra page. Passed make engine-rooms, make build/last-heart-home, make native-portable, make native-preflight, make native-kit and tools/native/check-kit.sh on f960f1eb570e555be7f99205. The clean kit check covers Windows configuration and generation. No MSVC build, native Windows play, physical pad or remote session tested.
- Passed COOP_GAME_MENU=1 make test-home-window and its COOP_TEST_PARTNER=1 variant. Checked Falco's four colors and Fox wrapping backwards from the first to the last. Opened Rules and returned to green Fox. Confirmed the outfit at the intro, in combat and on the results screen. Parsed both local Encounter-001.slp files with classic_opener.game_start and found Fox, costume index 3 and team 0 in both. Private software-rendered captures and logs are in .local/ui21.
- COOP_GAME_MENU=1 COOP_TEST_CONTINUOUS=1 make test-home-window initially stopped at the new replay assertion because the history fixture shadowed Python's sys import. Moved the import and passed the rerun. Checked both local Practice recordings for the third costume on team zero, then returned Home and played, paused and resumed Couch in the same process and window.
