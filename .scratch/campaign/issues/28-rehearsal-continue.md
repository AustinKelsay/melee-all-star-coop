# Verify the corrected continue check in the full rehearsal

Status: ready-for-agent

Blocked by: 22

## Acceptance checks

Run `COOP_CAPTURE=1 python3 tools/arena_window.py full` uninterrupted on the current pair's Linux host. The previous live driver waited for scene 13 while the continue log correctly reported fight attempt 7. The final comparison passed separately after that fix. Confirm the updated driver exits cleanly through the continue without outside input. Check the x2 opponent label before Encore, the zero-Heart prompt and the final recap. Recheck the saved results with `python3 tools/full_classic.py PATH_TO_TEST`. Keep this assisted exercise separate from real player records and the pending physical online test.
