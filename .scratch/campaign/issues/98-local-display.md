# Keep local fights free of the network ping readout

Status: resolved
Blocked by: 97

## Acceptance checks

Hide the zero-ping counter only in new disposable Solo and couch game profiles. Preserve game audio, delay, controller inputs, roster scripts, real peer diagnostics and all machine settings. Check local fights and a real packaged guest in an isolated rehearsal.

## Comments

In the unassisted couch recording play.fW93LF the second fight shows Ping 0 ms over the stage. A one-screen game has no remote opponent. The pinned host already supports a per-profile display switch.

- `PYTHONPATH=tools python3 -m unittest discover -s tests -p test_windows.py` first failed on the missing `showping 0` line. Seven cases pass after combining `--local` with either roster script. The generated local settings differ from the paired settings only by that one line. Checked both the Linux script and the Windows launcher. `bash -n tools/arena/play.sh` passed.
- Only one-screen sessions get the setting. Streaming and paired sessions keep the engine default. The window driver now checks both actual settings files after startup, including the headless partner locally and the installed guest in Wine.
- `JOBS=5 tools/arena/build.sh`, `UV_OFFLINE=1 make native-preflight`, `UV_OFFLINE=1 JOBS=4 make native-portable` and `make -j3 test test-pads test-classic-room test-classic-presets` passed. 108 Python cases, both virtual controller suites and 7,776 Classic presets. Both platforms report `386a5894d061c562a7406864`. ZIP SHA-256 `34cb4b29582be914bb5fc49b6d339bb5c58cb9d7ee25acb4cd02e48e7380ae60`.
- `make -j2 test-desktop-pads test-journey-presets` passed, including fullscreen launch, device release and 7,776 route settings for each optional campaign. The menu was driven by scripted keys on a private X display. All game tests below used `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 SANCTUARY=walk` with dummy or isolated audio.
- `COOP_TEST_PLAYER_ROUTE=1 COOP_TEST_DESKTOP=1 COOP_TEST_MODE=adventure python3 tools/arena_window.py play` passed using a local recording wrapper with extra time on the new menus and an extra Ready / withdraw at the fork (play.Fs4NTY). Ordinary combat, two input streams and the Melee roster. The first fight took one continue, the team chose Trial at 36% / 100%, agreed to heal, undid both votes, agreed again and reached fight two with 0% / 100% and one Heart. Compared the screenshots of the same second fight with play.fW93LF. The local ping was gone, and the goal and delay indicator remained.
- `COOP_TEST_PLAYER_ROUTE=1 COOP_TEST_DESKTOP=1 COOP_TEST_MODE=roguelike python3 tools/arena_window.py reselect` also passed through the recording wrapper (play.7bd46A). Ordinary Solo opener, no retries, gear, map, three-coin Herbal Tea purchase at 46% / 100%, heal, undo, heal and 0% / 100% with one Heart in the next fight. Checked the Solo fight screenshot without ping. A silent local 36.6 second clip in ignored `dist/Campaigns.mp4` shows the original launcher and choice screens from these two sessions. Inspected the contact sheet and decoded the entire clip with `ffmpeg -v error -xerror -i dist/Campaigns.mp4 -f null -`.
- `COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 tools/native/wine.sh native` passed (native.7bb_5zxg), fresh Windows ZIP extraction under Wine and isolated simulated link. No ping setting in either client profile. The host screenshot showed 81 ms and guest 82 ms in Sanctuary. Both recorded agreement, undo, re-agreement and the next fight at 0% / 8% with three Hearts left. 502 dropped packets, 987 rollbacks, 30 inside Sanctuary. Deepest seven frames. Match medians 81–84 ms. Scripted combat. No actual Windows computer, real link, physical controllers or speaker check.
