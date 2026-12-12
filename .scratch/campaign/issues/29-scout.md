# Scout the actual Classic route before readying

Status: resolved

Blocked by: 12, 13, 14, 15

## Acceptance checks

Open the route from fighter select with either trigger, or R on keyboard and U for shared-screen P2. Verify 7, 13 and 25 fights, directional navigation and changed settings. The opener is up next, with no clears. Preserve trophy access, block hidden actions until neutral and leave the other rollback screen independent. Check Solo, shared-screen and a Windows guest rehearsal.

## Comments

- Added tests first. The guide had no opening fight parameter and the virtual adapter could not open the route. Added a one-based home fight for this screen. Both shield triggers and analog travel work. Z still enters trophies. Browsing uses the active Run's plan and never enters a menu packet.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed, including both emulated triggers on port four, shared P2 after switching to 25 fights, independent paired views for all lengths, blocked hidden actions, 49 Python checks and all 3,888 presets. Linux and Windows built locally. Preflight and portable verification passed for aa96c2ecd9a59a9bc2f986d9.
- `COOP_TEST_SCOUT=1 COOP_CAPTURE=1 python3 tools/arena_window.py setup` passed. Changed Solo from 7 to 13 fights and confirmed the map showed 0 wins, Fast Friends on the opener, Balloon Club on Dream Land and Encore. The real starting match kept the selected fighters and settings.
- `COOP_TEST_SCOUT=1 COOP_CAPTURE=1 COOP_TEST_DEFAULT_ROOM=1 COOP_TEST_CLASSIC=1 LINEUP=themed GOALS=teamwork FINALE=encore python3 tools/arena_window.py practice` passed with a private window recorder around the preview. Shared P2 browsed, returned unready, then both players voted, moved and crossed into fight two. Reviewed the 11.6 second recording at dist/Playable-Sanctuary/Scouting/P2-Route.mp4. Captures stay out of version control.
- `COOP_TEST_SCOUT=1 COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_GALLERY=1 COOP_TEST_RULES=1 tools/native/wine.sh native-live` passed. Verified the guest map and host fighter select side by side, plus guest navigation to the themed duo and Encore. Each side moved for 25 frames. 107 simulated packet drops, 81–83 ms median ping, 22 rollbacks up to seven frames. The two recordings agreed. This uses the Windows package under Wine and an isolated Linux network on one machine. No physical adapter, audio or remote Internet check.
