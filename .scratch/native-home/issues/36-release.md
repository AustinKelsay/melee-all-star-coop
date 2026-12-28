# Ship The Last Heart v4.2.0

Status: resolved
Blocked by: none

## Acceptance checks

- Recognize v4.2.0 as current and offer the next stable update.
- Match the player guide to the shipped menus and controls.
- Verify Linux and Windows packages, publish the release with checksums and leave the installed game usable.

## Comments

- PYTHONPATH=tools:tests .local/remote-env/bin/python -m unittest test_updater reproduced the old version, then passed all 17 tests. Updated the launcher verification fixture to offer v4.3.0 locally.
- make test-pads caught two stale inputs after Partner moved to the first page. Check Length, Difficulty and Partner in order and assert that Team & Options opens on the partner fighter. PATH="$PWD/.local/remote-env/bin:$PATH" make -j3 test test-classic-room test-pads test-desktop-pads pro-ai-check passed, including 421 Python tests and 3,183 HUD frames at six resolutions.
- make native-portable, make native-preflight, make native-kit and tools/native/check-kit.sh passed. Both platforms use 822bfd009169e597807d7b89. The seven private game checks for this unchanged engine are recorded in ticket 35.
- python3 tools/build_guide.py --clean-only --previews produced 14 pages. Reviewed the layouts. Repacked with PYTHONPATH=tools python3 -m native.portable and verified with PYTHONPATH=tools python3 -m native.check_portable. The extracted Windows host passed --bench-pro-ai with the matching runtime and local model under Proton Experimental after adding Proton's vkd3d libraries to the disposable prefix.
- Staged both candidate ZIPs through v4.1.0 updater.apply using local file responses. Checked a v4.1.0 Linux source tree and a simulated Windows App folder, including a preserved .local save fixture, launcher version, Linux executable bit and engine stamps. No native Windows playthrough, physical controller or remote peer check for this release.
