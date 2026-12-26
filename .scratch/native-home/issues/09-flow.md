# Continuous campaign presentation

Status: resolved
Blocked by: 08

## Player outcome
Navigate the private room and advanced rules in the engine, move from the roster to fights with coherent feedback, and celebrate with animated winners.

## Acceptance checks
Verify local and paired paths, game sound events, compact layout, animation and the stock fallback.

## Comments
- Saved the previous local binaries, ZIP and captures. Start from c71b06f and 851f5aa3ae16729a5b0c1c71.
- Rebuilt the Linux host and private game with make engine-rooms. The front shares the quick-play input model. The launcher owns networking and opens new seats in the same window. Its private command directory carries a short code and agreed settings, never the room token. More Options or Y opens the four quick modifiers. X there opens the full launcher.
- Tests first failed for missing room labels, journey choices, two-line room summaries and command acknowledgement. The final bridge publishes before clearing the command so a retry cannot see the stale rejection. Earlier virtual room runs sent inputs before the embedded client was ready. Waiting for the first 120-frame marker fixed the test. A capture also caught Escape opening the port menu. The Linux front now consumes it exclusively.
- COOP_GAME_MENU=1 make test-home-online passed on two isolated local displays with a loopback signal server. Checked a hosted Adventure Run at 1.5x launch on the guest, code entry, Ready, two embedded rosters, guest Back, a second Ready and a second launch in the original room. Rechecked the host capture for the stray Escape menu.
- SANCTUARY=walk COOP_CAPTURE=1 COOP_TEST_CELEBRATION=1 LAST_HEART_RECORDS_ROOT="$PWD/.local/flow/verified" python3 tools/arena_window.py clear passed. This is an assisted final fight. The two 32-frame loops were ready before the results screen at 13.71 and 24 frames per second. Comparing central 48 by 89 pixel regions on the two captures showed 735 and 1,086 changed pixels above a 12-channel-value threshold. Checked recap and both players confirming a new Run. Missing clips retain the still pose fallback.
- make -j2 test test-classic-room test-pads test-desktop-pads passed. The final make test included 334 Python cases. make test-hud passed 3,165 frames at six sizes, checking exclusive game menu cues and fallback audio, plus no duplicate roster, loading, fight or recap panels. Removed the old roster layer after spotting a duplicate in the first virtual capture.
- make native-portable, make native-preflight, make native-kit and tools/native/check-kit.sh passed. Linux and the Windows ZIP match ed8533bf0267ada1f80723a7. The original build and ZIP remain in .local/flow/base. To opt out locally, use COOP_GAME_MENU=0 for desktop quick play or COOP_STAGE_OBJECTS=0 for the stock local renderer.
- The host still draws the optional detailed guides, map, gallery, world interaction prompts, practice and legacy menu routes. The private game draws the main campaign panels. Windows retains its existing launcher. Physical controllers, speaker output, a physical Windows computer and remote peers were not tested. Virtual runs use disposable records. No publication or machine setting changes.
- COOP_GAME_MENU=1 make test-home-window printed PASS after the virtual app closed. The surrounding command later exited with signal 15. The captures show Items Off in advanced rules, Hard at the Solo roster, then the first fight and HUD.
- COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_OBJECTS=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native passed the regional network check on the preceding build. The compact capture showed the port ping on top of the Heart count. Shifted the paired header and verified separation on the final Windows package under Wine.
- The first paired test of the final build stopped before its after.json network snapshot. Both players had already confirmed all four scenes. Checked the saved data with verify_confirmations, verify_portal and rollback_evidence on both sides. The split preserved four Hearts and the agreed heal left three. Both players started fight two at 0% and 8%. Observed 330 rollbacks, 58 in Sanctuary, at most seven frames deep with zero desyncs.
- python3 tools/next.py, git diff --check and git diff --cached --check passed. Only local project changes were committed.
- Follow-up on ed8533bf0267ada1f80723a7 with COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_OBJECTS=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native passed. Both network snapshots were recorded. The isolated regional simulation dropped 216 packets with 46,784 sent and measured median pings of 79 to 82 ms. Linux and the Windows ZIP under Wine reported zero desyncs over four scenes, 328 rollbacks including 60 in Sanctuary, and a maximum depth of seven frames. Rechecked both replays, confirmations and Heart counts. This was a local simulation.
