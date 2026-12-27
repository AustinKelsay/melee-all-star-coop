# Take the visual Solo player past the opening fight

Status: resolved
Blocked by: none

## Acceptance checks
- Opt into a full Classic attempt with private records and the same local keyboard path. Preserve the opener and blind checks.
- Choose a Heart or save it, traverse Sanctuary and cross-check the next starting damage, Heart balance and both replays. Continue a loss without restarting the Run.
- Distinguish defeat, victory and incomplete tests. Keep per-fight evidence and limits on time and model calls.

## Comments
- Baseline 88a39fe on build 487af0503b7b28ae60016211. Normal win 20261227T032526002203Z ended at the first Sanctuary and Easy win 20261227T033337681058Z did too. Neither attempted a second fight.
- Started with failing campaign, scene isolation and reporting tests. Added an explicit seven-fight Normal check with 60 decisions and 1,800 seconds by default. The ordinary build and standard suite stay unchanged.
- Ran `make playtest PLAYTEST_ARGS="--checks campaign --live --record"`. The first launch exposed a missing session dispatch. After fixing that, 20261227T034054746742Z reached Game Over on seed 2993800719. The outer shell exited while the isolated session continued. Rebuilt the report with `make playtest PLAYTEST_ARGS="--review 20261227T034054746742Z"` after the session finished.
- Red Fox beat Pikachu at 73%, chose a Heart, left Sanctuary at 0% with one Heart and lost to Link three times. Both retries kept the matchup. Four battles and a portal visit produced ten matching recordings. Mistral made 25 requests with no timeouts. Reviewed the silent recording and its review/highlights.mp4 cut.
- Rechecked the archived logs and replay pairs with the final result, damage and campaign history checks. Updated the combat schedule after this run because the first four decisions were bunched together. The new spacing, saving, exhausted Hearts and a seven-win finish have offline coverage only. Two local clients and virtual input only. No remote match, physical controller, Career changes or live campaign victory.
- `PATH="$PWD/.local/remote-env/bin:$PATH" make -j3 test` passed the native checks and 390 Python tests.
