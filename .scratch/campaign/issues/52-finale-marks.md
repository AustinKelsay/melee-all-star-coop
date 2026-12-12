# Collect a clear mark for each Classic finale

Status: resolved

Blocked by: 51

## Acceptance checks

Show Elite, Encore and Boss Duo clears separately in the trophy room and announce a new finish once. Restore existing records without replaying old Runs. Preserve the six medals. Exclude shortened rehearsals, losses, guests and Practice. Check the results and trophy screens at two aspect ratios.

## Comments

- Added failing tests for a new ending without a new medal, old records, a truncated Run, reloading and a rehearsal. All six medal IDs keep their values. The next three bits represent confirmed Classic clears in the local gallery. No database migration, no peer data.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed including 62 Python tests. 144 existing previews matched. Preflight and the Windows ZIP agreed on b7fe711ef4091b5697d66073.
- `COOP_CAPTURE=1 python3 tools/arena_window.py full` verified a Short Hard Encore Practice victory at the second attempt, 17 rival KOs, six rooms, 14 scenes, zero Hearts remaining and no career. Checked the actual recap and outcome in 16:9 and 4:3.
- On a disposable virtual Solo profile, two synthetic complete histories restored Elite and Encore and left Boss Duo locked. Separately linked a private render fixture with a simulated Boss Duo victory through the Run API. Checked a first clear alongside a medal at 16:9 and a clear alone at 4:3. Neither test wrote a player record. The results button still says RETRY for a fresh Run. Clarify that with the new sky prompt.
