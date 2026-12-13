# Keep applied Rules through local character reselect

Status: resolved
Blocked by: 80, 85

## Acceptance checks

Return to fighter select from a completed or interrupted local session with the current seed, fight settings, practice fight if applicable, and Solo partner and level. Never carry over combat progress, human fighter picks or a stale Ready. New launches still use the requested settings. No change to private invites or player profiles.

## Comments

The last Solo session applied Very Hard, Competitive stages and a level 9 partner. After returning to fighter select the next fight used the opening Easy preset with a level 7 partner. Checked the separate logs from the same launcher.

- The new `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 SANCTUARY=walk SELECT=doubles COOP_TEST_KEEP_RULES=1 python3 tools/arena_window.py reselect` test failed on the earlier build with a lost CPU level. It now passes. The re-opened Doubles roster had no human coin and picked a different fighter. The fresh fight ran on the selected Competitive stage at level 3 with the level 8 partner and the applied seed. This used a virtual keyboard, two local clients and disposable profiles.
- A local return writes only the active settings, practice index and CPU to the just-ended room. The launcher revalidates the spec and starts new clients with fresh profiles. This also retains the current seed if the Run started with a random one. Separate launches still use their requested settings.
- Built Linux and the Windows kit from local caches. Preflight and ZIP version agreed on af34dcb96b9c05bf60d263d4. Passed `make -j3 test test-pads test-classic-room test-classic-presets` including the complete Classic settings round trip. Also ignored a transient Wine window disappearing during private window discovery after a BadWindow startup failure.
