# Choose Full Run or Single Fight from local Classic settings

Status: resolved
Blocked by: none

## Acceptance checks

- Lead with both choices in Solo and couch Classic, on the grid and Melee roster. Distinguish one matchup from route length. Let P1 apply or cancel while retaining picks, partner, seed and other rules.
- Start both seats in the chosen mode even when the launch requested the other one. Preserve ordinary progression, credit and Clean Sweep for full Runs. Keep retries and reselect in the applied mode. Practice never earns credit.
- Preserve invite review, other campaigns, scripted Practice and existing launch commands. Check both layouts on isolated displays and keep a matching private build pair.

## Comments

The controller playtest opened a single fight on a seven-fight route. The old panel replaced Run length with Practice fight and provided no way back to a full Run.

Local Classic now opens on a two-way Play mode control. Left selects Full Run and right selects Single Fight. In practice, Matchup selects a fight and Route length changes the available fights. Shortening the route keeps the chosen number in range. The preview and both clients use the same applied choice. Register eligible Classic lobbies before play so a practice launch can earn records after switching to Full Run. Only confirmed full Run outcomes emit records.

## Checks

- The initial `build/test-setup` check failed to switch modes. The first `make test-pads` check caught the hidden client starting the launch mode after P1 selected a different fight. A held direction also reproduced a second unwanted toggle. All three cases passed after the fixes. Invite review and the two branching campaigns retain the previous rules.
- Ran the following isolated Linux window checks on build `dde545b6ff38a762b589950c` with `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 SANCTUARY=walk`. Inspected the grid and the Melee roster at 1152×648 and 864×648.
- `COOP_TEST_SWITCH=1 COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 python3 tools/arena_window.py setup` passed (play.3PCBed). Switched out of one-fight practice. Both clients started at 1/13 with three Hearts, earned the goal, selected a Heart, undid it, healed and reached fight 2 with three Hearts.
- `SELECT=doubles COOP_TEST_SWITCH=1 COOP_TEST_ROSTER_RULES=1 python3 tools/arena_window.py fight-couch` passed (play.tfusE9). The full Run changed to a single fight. Both attempts played 10/13 on Battlefield at level 7. Compared fighters, teams, costumes and movement in both recordings. No Clean Sweep, records or Sanctuary. P1 withdrew a retry before both confirmed.
- `SELECT=doubles COOP_TEST_ROSTER_RULES=1 COOP_TEST_PARTNER=1 python3 tools/arena_window.py reselect` passed (play.01gQBq and play.tgqrCO). Pro Yoshi stayed selected after quitting and picking a different P1. Replayed the Solo, practice and quit logs in disposable registered career folders. Reading twice gave one win and one bonus Heart for the Run, zero for practice and zero for the quit.
- After the last control change, `make test-pads`, `make test test-classic-room` (192 Python tests plus C++ checks), `tools/arena/build.sh`, `UV_OFFLINE=1 make native-portable native-preflight pro-ai-check`, `bash -n tools/arena/play.sh` and `python3 -m py_compile tools/arena_window.py` passed. Matched Linux and Windows at `c5309c1bfbd436d28e12301d`. Verified checksums under `.local/recovery/mode-c5309c1bfbd436d28e12301d` and for the previous rollback pair.
- The gameplay checks used scripted inputs before the final held-direction guard and hint wording. The final guard was verified with the input tests. No physical controller, Windows gameplay or two-computer test of this change. Left the user's game closed.
