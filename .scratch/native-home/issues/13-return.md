# Make local setup quick and predictable

Status: resolved
Blocked by: 12

## Player outcome
Use Start immediately, change modes and get back to the same quick setup without a flash or an avoidable wait.

## Acceptance checks
Measure a fast Start from a fresh launch. Check both seats, the first roster frame, selection and rules after Back, and practice to couch play. Preserve dedicated clients and fallback timing.

## Comments
- Baseline 90898b0 saved with screenshots and local packages in .local/continuous/polish-base.
- Reproduced the empty page before fighter select with COOP_GAME_MENU=1 COOP_TEST_CONTINUOUS=1 and tests/home_window.py on isolated Xvfb. Start to the first logged roster page took 10.06 seconds on 90898b0. New Home return and page text tests also failed before implementation.
- make engine-rooms and make build/last-heart-home rebuilt the private Linux client. make -j3 test test-classic-room test-pads test-desktop-pads passed 342 Python tests, C++ checks and virtual pads.
- A launch under load stalled at scene 28. The hidden engine thread shared the visible engine's working directory and relative memory card. Gave it a private card path and required both seats to produce their own card files in the window test.
- Repeated the Xvfb drill on the final build. Start to first roster took 1.05 seconds in the full run and 1.05, 0.93 and 0.81 seconds in three fresh launches through fighter select. This measures the Home transition on a software display. Local startup still uses timed inputs. Dedicated clients keep their original schedule.
- The full window test passed with no intervening blank page. Checked 1152x648 and 800x600 captures, Couch selection and Items Off on return, P2 pick and undo, Practice fight 2 ending in defeat without scoring, then a Couch fight through frame 180 with matching checksums in the same process and window.
- COOP_GAME_MENU=1 make test-home-online initially mistook the hidden seat for the visible one. Waited for the visible renderer in the harness. Two isolated local desktops then passed host, join, guest Back, return and a second Run, including on the final build.
- make native-portable, make native-preflight, make native-kit and tools/native/check-kit.sh passed for build c9e8caa9e3c560986731ba43. Windows packaging and kit configuration only. No Windows playtest, physical pads, remote players or full campaign completion in this pass.
