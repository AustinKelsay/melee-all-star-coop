# Final v3.2 Verification, Guest Kit Refresh and Playtest Ship Readiness

Status: resolved
Blocked by: 05

## Acceptance checks

1. Full offline suites pass with zero skips: `make -j4 test test-pads test-desktop-pads test-classic-room bench-pro-ai bench-hud`, all Python tests under `.local/remote-env/bin/python`, and `check_portable.py`.
2. `dist/Last-Heart-Windows.zip`, `dist/Last-Heart-Guest-Prompt.txt`, and `dist/The_Last_Heart_Player_Guide.pdf` all match the final build stamp and verified SHA-256.
3. `git status` is clean, `git diff --check` passes, and `python3 tools/next.py` shows all `v3-2-preplaytest` tickets resolved.

## Comments

- Final full sweep passed 100%: 30+ C++ test suites, 1,054 headless HUD frames across 6 resolutions, 44 paired room cases, 20 pad scenarios, 5 desktop pad scenarios, 19 audio cues at 32/44.1/48 kHz, 235/235 Python tests (0 skips), `bench-pro-ai` (all 7 models bit-exact parity), `bench-hud` (25.1 us/frame avg at 720p, 29.8 us/frame at 1080p), and `native.check_portable`.
- Verified matching Linux & Windows build stamp `f3a1d636b37f4821028e8954`, `dist/Last-Heart-Windows.zip` (`SHA-256 e3d0d74874219e3b79d6139a504ce0217ed8aca8c128898a28b1c9eb9d6184be`), `dist/Last-Heart-Guest-Prompt.txt`, and 12-page `dist/The_Last_Heart_Player_Guide.pdf` (9.46 MB).
- Clean working tree, `git diff --check` passed, and `python3 tools/next.py` confirms all 6 `v3-2-preplaytest` tickets are resolved. Ready for tonight's playtest.
