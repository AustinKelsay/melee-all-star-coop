# Track a Doubles trophy across fights

Status: resolved

Blocked by: 45

## Acceptance checks

Show progress toward two Doubles Hearts in a single Run, including after a continue. Celebrate the earned milestone once, make it visible in the trophy room and restore it through the existing local record. Keep separate Runs, older careers, guests and Practice safe. Verify on real game screens and with private test records.

## Comments

- A sixth medal occupies the next free bit in the existing host mask. Two confirmed Doubles bonuses in one Run is a provisional target. The count measures bonuses earned, independent of how many Hearts are left. It caps at 2/2 in the room, roster and recap. The gallery uses a three-column, two-row layout with local prompts. A guest or Practice player sees the Run counter and requirements without a new career record.
- Started with failing checks for the second award after a continue, the missing saved trophy and the missing two-seat progress text. `make -j4 test test-pads test-classic-room test-classic-presets` passed, including 60 Python tests, same-Run deduplication, an older five-medal mask, paired screens through wipes and disputed votes, and 5,184 presets. `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` verified build 55af19ea861f97616e6989c7. The original 144 previews still match.
- `COOP_TEST_GALLERY=1 COOP_CAPTURE=1 python3 tools/arena_window.py doubles` with local recording captured the preview gallery, progress at 1/2 with one Heart left, 2/2 after Split KOs, the compact 4:3 overlay, the roster and the 2/2 victory recap after a finale wipe and retry. No career events or trophy notifications in Practice. `python3 tools/full_classic.py PATH` confirmed 26 different opponents, 3/4 challenges, 14 battles and 12 visits across both recordings. All three silent clips decoded with ffmpeg.
- For a real award check, copied the Linux host, launcher and record collector to a disposable test root. Allowed registration only inside that copy with virtual controls and a new private SQLite database. No changes to the normal launcher's virtual-session exclusion. In Solo on seed 335026, Standard Normal, Home mix, Vanilla, Curated items, Themed, Doubles, Encore with level 8 Sheik, scripted P1 movement left the CPU partner to fight. No Practice damage assist. The first win earned One-Two (3s), the fourth earned Full Credit (2 KOs). Both replays matched both goal receipts and three P2 heals. The first seat alone logged one Teamwork and one Double Act unlock. Closing in Rest, reopening the private launcher and holding Q showed 2 of 6 gold medals in both wide and 4:3 views. The isolated lobby report restored mask 33 with four wins and two bonuses.
- `COOP_CAPTURE=1 COOP_TEST_GALLERY=1 COOP_TEST_DOUBLES=1 COOP_TEST_CLASSIC=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` passed with the packaged Windows guest. The guest saw local requirements only at fighter select and 1/2 Run progress in the room. The host stayed in its own lobby while the guest browsed. 224 simulated drops, 325 rollbacks (64 in Rest), maximum 7 frames. Four Hearts survived the split, then one paid for the agreed heal. One computer, virtual displays and scripted controls throughout. Real Windows hardware and two remote people remain open.
