# Follow Clean Sweep in the walking Sanctuary

Status: resolved

Blocked by: 39

## Acceptance checks

Show opted-in teams their joint survival progress in Rest and the roster. Identify the first confirmed break in the streak even after continuing, healing or earning a later bonus. Clear the history on restart. Keep the recap and both room layouts legible, fix the cropped Windows landmark hint, and add nothing when the goal is off. Check a live Solo KO and both native test seats, including split votes. Capture Teamwork during a Standard Run and compare recorded decisions and clocks. No new reward, invitation field, record format or gameplay rule.

## Comments

- The failing review and paired-room checks now pass. Guard P2 can still pay when P1 fell. Loss attribution uses stable seat IDs and only the first confirmed KO matters, including double KOs, stale reports, repeat continues and a fresh Run. Without opt-in there is no loss notice. The marker stays in memory and does not alter the record or vote format.
- Inspected a first guest capture and caught an arrow drawing across the new text. Moved it next to the portal label when Clean Sweep is on. Fixed the cramped landmark hints. Rebuilt both targets and repeated the check at 896×504. The label, arrow and guide now fit independently.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed. `make native-preflight`, `PYTHONPATH=tools python3 -m native.check_portable` and a 144-route comparison passed with 32201615aa7f8c3059090a24.
- `COOP_CAPTURE=1 COOP_CHECK_COMMANDS=1 COOP_TEST_SWEEP=1 SANCTUARY=walk COOP_TEST_CLASSIC=1 COOP_TEST_TEAMWORK=1 COOP_TEST_WALK_SPLIT=1 tools/native/wine.sh native` passed including Check, Join and Report. Host and Windows guest showed 1 / 13 together, Fast Friends 7s / 60s and four Hearts across the split. The next fight started at 0% and 8% with three Hearts. There were 226 simulated drops and 328 rollbacks, 61 in Rest. Private Linux loopback and Wine with scripted inputs, no Internet peer or physical controller.
- `COOP_CAPTURE=1 COOP_TEST_SWEEP=1 SANCTUARY=walk python3 tools/arena_window.py setup` passed. Solo enabled Clean Sweep from the lobby. P1 fell, the level 8 CPU won at 97%, and both 16:9 and 4:3 reported the first KO. P1 healed and P2 kept 97% through the portal.
- Ran `COOP_TEST_SWEEP=1 COOP_TEST_SCOUT=1 COOP_CAPTURE=1 python3 tools/arena_window.py standard` with a local window recorder on private Xvfb. Both seats opted in. Fight 5 started at 0% / 29%. P2 showed +3% at 32%. P1 ended at +12% against the +10% goal. Missing Cover Me left Clean Sweep active. P2 fell in fight 6, the team continued on fight 9 and earned Stand Together on fight 10. Both recap pages showed the original fight 6 KO and two of four goals. This was assisted Practice with 300% CPU starts.
- `python3 tools/full_classic.py PATH_TO_TEST` rechecked 26 paired scenes with 14 attempts, 12 portals and all 26 opponents. Screens and three raw silent clips stayed in ignored dist/Playable-Sanctuary/Teamwork alongside a trimmed 40.8s highlights MP4 verified with ffmpeg.
