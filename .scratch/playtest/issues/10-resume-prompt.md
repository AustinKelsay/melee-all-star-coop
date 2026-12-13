# Tell the team whose controls are holding up Sanctuary

Status: resolved
Blocked by: 08

## Acceptance checks

After closing the guide with a gameplay input still held, make clear which local player needs to let go before moving or picking up a Heart. Handle P1, P2, both, Solo and a private invite. Keep the hint off when releasing normally. Remove it on neutral without an extra action. Check 4:3 and widescreen and avoid covering the fighters or the pickup.

## Comments

After the release guard in play.Iibfb7 stopped unwanted actions, both released-guide captures still offered pickup and Hold Guide while controls were blocked. A teammate holding shield could leave the other player wondering why their buttons did nothing.

### Resuming after the guide

- `make -s build/test-guide && build/test-guide` first failed to name the player still holding a control. The guard now retains the two local input flags. A normal release is silent. If a hold persists for twelve input polls, the usual actions give way to a reminder for P1, P2 or both. On neutral the hint clears without another button. A new press works immediately.
- `make -j3 test test-pads test-classic-room test-desktop-pads test-journey-presets test-classic-presets` passed. The SDL couch and port 4 Solo tests check the hint and restored movement. A private comparison against 446f3d8 (`.local/verify-release-10/compare`) exercised 2,000,000 guide updates. Open state, owner, team view, selected fight and the input block agreed on every update. Checked the waiting player independently for both seats and simultaneous holds.
- `JOBS=5 tools/arena/build.sh`, `UV_OFFLINE=1 make native-preflight` and `UV_OFFLINE=1 JOBS=4 make native-portable` passed. Pair `333e0ccc2196d5fdb6607d52`. The GameCube PDF also passed its two-image, page and text-bounds checks and `qpdf --check dist/Campaigns.pdf`.
- Window commands used disposable profiles and isolated displays with `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 SANCTUARY=walk`. `COOP_TEST_CLASSIC=1 COOP_TEST_STATS=1 COOP_TEST_HEAL_UNDO=1 tools/native/wine.sh native` passed with a freshly unpacked Windows guest (native.ix4nhad5). Holding its shield after closing the roster showed P2 only on the guest. The host retained Wait for P2 and Undo. Releasing restored Agree on the guest. The heal, undo and next fight agreed through 1,000 local rollbacks including 31 in Rest. Simulated regional link with 502 drops and 81–85 ms match medians.
- In play.UhIJnt both recordings kept both fighters idle for the first 363 frames. Confirmed the correct reminders, restored pickup and a successful exit. The later P2 movement assertion failed. Under load, the fixture's 1.35 second press lasted 29 game frames. P2 ran from -62.7 to -5.39, short of the required midpoint. Made the script hold through three actual 30-frame sample intervals. Kept the crossing requirement unchanged.
- `COOP_TEST_COUCH_GUIDE=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_AUDIO=1 python3 tools/arena_window.py practice` passed (play.PLrnvY). P2 crossed the midpoint and reached 56.27 with 71 rightward samples. Both copies stayed idle for 421 frames until the intentional pickup. Checked P1, P2, both, the restored button and unobstructed 4:3 and widescreen views. `COOP_TEST_CLASSIC=1 COOP_TEST_WALK_SPLIT=1 COOP_TEST_AUDIO=1 COOP_TEST_STATS=1 python3 tools/arena_window.py practice` also passed (play.TzppzN). The second visit retained all four Hearts after the split and spent exactly one after agreement.
- `COOP_TEST_STATS=1 COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 COOP_TEST_CROUCH_PICKUP=1 python3 tools/arena_window.py setup` passed with unassisted Solo combat and virtual key presses (play.UOizJf). The guide identified P1, preserved the pending heal, and restored Undo after release. Checked the refreshed Windows PLAY.txt inside the ZIP with `PYTHONPATH=tools python3 -m native.check_portable` and repeated host preflight. Private Windows testing here used Wine on one computer. Couch Practice and paired combat were scripted. No hardware, external link or speaker test.
