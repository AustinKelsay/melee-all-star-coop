# Verify the corrected continue check in the full rehearsal

Status: resolved

Blocked by: 22

## Acceptance checks

Run `COOP_CAPTURE=1 python3 tools/arena_window.py full` uninterrupted on the current pair's Linux host. The previous live driver waited for scene 13 while the continue log correctly reported fight attempt 7. The final comparison passed separately after that fix. Confirm the updated driver exits cleanly through the continue without outside input. Check the x2 opponent label before Encore, the zero-Heart prompt and the final recap. Recheck the saved results with `python3 tools/full_classic.py PATH_TO_TEST`. Keep this assisted exercise separate from real player records and the pending physical online test.

## Comments

- An interrupted process was replaced with a clean rehearsal. On 559093c, `COOP_CAPTURE=1 python3 tools/arena_window.py full` passed from launch through automatic window close. Two isolated Linux clients completed eight assisted combat attempts and six visits, with no desync or career entry. Both recorded fight 7 after attempt 7, a 34% / 100% opening, a wipe and a 0% / 0% retry.
- `python3 tools/full_classic.py .local/arena/play.j6jEb3` independently passed on the saved recordings. Reviewed the last room and recap. Peach x2, zero Hearts and Ready were visible. Seven wins, one continue, three Hearts spent, one goal met and one missed matched the logs. Stills are in ignored dist/Playable-Sanctuary/Recap. No live controller or remote Windows player participated.
