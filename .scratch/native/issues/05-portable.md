# Join from Windows without development tools

Status: resolved

Blocked by: 03

## Acceptance checks

- The Windows guest extracts a private zip and supplies an ISO. No compiler, installed Python or Git required.
- Build a real Windows executable and bundle the transport runtime. Keep the original disc, profiles and login data out of the zip. Verify stock dependencies before use.
- Exercise the packaged entry point on the available platform. Record limitations and keep the source build available.

## Comments

- Built the Windows x64 executable on Linux using the authorized xwin SDK. `make native-portable` produced `dist/Last-Heart-Windows.zip` (54,011,093 bytes). `PYTHONPATH=tools python3 -m native.check_portable` passed. The archive contains the compiled host, embedded Python and Windows wheels. The compatibility stamp matches the prepared Linux host. SHA-256 of this test ZIP is `874527e7b7bbecd4edbdf14178fc4b18d3a362b7057deac5ccb02f6927ec5cc3`.
- `make test test-pads native-windows-check` passed with 25 Python tests, C++ campaign and simulated adapter checks, the separate source kit and Windows cross-compilation checks. First-launch testing found the private account lock also hid the Direct selector. The paired test menu now permits that selection with the account and public matchmaking locks still enabled.
- `tools/native/wine.sh native-live` passed. The actual extracted Windows guest launched from `Join.cmd` under Wine against the Linux host. The two seats moved independently for 18 and 28 frames. The recorded fight codes and scores matched at 80–85 ms median ping with 167 packet drops and 18 rollbacks up to seven frames. Software rendering caused substantial stalls.
- An earlier practice run reached a split vote, agreed healing, completed both encounters with matching recordings and retried. The retry had matching confirmed results and scores but five different recorded fighter states on the final five frames. The strict check failed. See [the replay follow-up](06-replay-tail.md).
- All game checks used one machine, an isolated test network, pre-staged verified stock release, virtual display and keyboard input. First-run Internet download from Windows, private Internet pairing, real Windows hardware, sound and physical controllers remain for ticket 04.
- The next practice test matched all three recordings, but a background engine message split the first Windows peer confirmation mid-line. This caused a missing fight code. Added a regression case for separate campaign messages and split the Windows launcher’s log streams. Repacked with the same executable and repeated the unit, adapter and source kit checks.
- Final ZIP passed `tools/native/wine.sh native` against Linux. Two fights matched across 3,825 recorded player frames, including the split vote and heal to 0% and 8%. Both players retried. All three recordings, scores, confirmed results and terminal codes agreed. There were 158 drops, median pings of 80–85 ms, 283 rollbacks up to seven frames and zero reported desyncs. The earlier intermittent replay difference remains open.
