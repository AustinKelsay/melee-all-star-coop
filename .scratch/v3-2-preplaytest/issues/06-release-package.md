# Final v3.2 Verification, Guest Kit Refresh and Playtest Ship Readiness

Status: ready-for-agent
Blocked by: 05

## Acceptance checks

1. Full offline suites pass with zero skips: `make -j4 test test-pads test-desktop-pads test-classic-room bench-pro-ai bench-hud`, all Python tests under `.local/remote-env/bin/python`, and `check_portable.py`.
2. `dist/Last-Heart-Windows.zip`, `dist/Last-Heart-Guest-Prompt.txt`, and `dist/The_Last_Heart_Player_Guide.pdf` all match the final build stamp and verified SHA-256.
3. `git status` is clean, `git diff --check` passes, and `python3 tools/next.py` shows all `v3-2-preplaytest` tickets resolved.

## Comments
