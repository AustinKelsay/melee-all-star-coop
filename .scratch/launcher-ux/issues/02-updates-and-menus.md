# Launcher updates and menu polish

Status: resolved
Blocked by: none

## Acceptance checks

- Read a trusted mirror or GitHub release. Require SHA-256, stage safe paths, recover from a failed replacement and preserve user files.
- Check focused rules, controller and keyboard tab navigation, campaign and guest credit, winning builds, Setup packs, updates and consistent finale names.
- Verify all three launcher flows at 1280×800 and 1040×760, plus the six-resolution HUD suite.

## Comments

Tested on the working tree based on 769136a. The first updater import failed before implementation. The final focused suite passed 61 tests, including Chromium with a simulated gamepad and loopback update downloads into temporary directories. The full suite passed all C++ checks and 289 Python tests with no skips. The HUD passed 2,278 frames. Doctor and all three flows passed with zero clipping and console errors. Cleanup preserved 65 artifacts including 38 screenshots in `/tmp/last-heart-verify-polish38c/proof/`.

```bash
export PATH="$PWD/.local/remote-env/bin:$PATH"
PYTHONPATH=tools .local/remote-env/bin/python -m unittest tests/test_launcher.py tests/test_updater.py
make test-hud
make test
RUN_ID=polish38c
harness=.agents/skills/verify-last-heart/scripts/verify_harness.py
.local/remote-env/bin/python "$harness" launch --run-id "$RUN_ID"
.local/remote-env/bin/python "$harness" doctor --run-id "$RUN_ID"
for flow in launcher-lobby career-records setup-and-packs; do
  .local/remote-env/bin/python "$harness" drive --run-id "$RUN_ID" --flow "$flow"
done
.local/remote-env/bin/python "$harness" cleanup --run-id "$RUN_ID"
python3 tools/next.py
git diff --check
```

The live browser used disposable records and a loopback release offer. Archive replacement ran only in temporary directories. The existing Windows ZIP staged successfully on Linux. No physical pad, Windows execution, live two-machine game, native rebuild or package build was attempted.

### Review follow-up on f7c2bb1

The working tree passed `PATH="$PWD/.local/remote-env/bin:$PATH" make test` with 297 Python tests, zero skips, the native policy transition check and 2,278 headless HUD frames at six resolutions. The new tests reproduced the stale pad at frame 30, the Summit overcount, blocked Career scrolling, unsafe session permissions and updater failures before the fixes. The updater tests used temporary installations and a separate process for lock contention. Native registration used a stand-in Linux sandbox and mocked Windows process creation.

`bash tools/arena/build.sh` compiled the patched policy worker and linked `melee_source`. The compiler emitted one upstream SlippiGame.h linkage warning. The host stamp matched `python3 tools/native/invite.py`.

The harness sequence above passed with `RUN_ID=review-f7c2bb1-3850952`. Checked directory modes 0700, file modes 0600, redacted launch output, process start time and the exact data directory marker. Doctor and all three flows passed with zero console errors and zero clipping. Cleanup removed data, session and log, preserving 65 files including 38 screenshots under `/tmp/last-heart-verify-review-f7c2bb1-3850952/proof/`. No physical controllers, live remote game, Windows execution or package rebuild. `python3 tools/next.py` and `git diff --check` passed.
