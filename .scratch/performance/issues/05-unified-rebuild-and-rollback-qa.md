# Sync patches, rebuild Linux and Windows, and run 0-desync rollback QA

Status: resolved
Blocked by: 03, 04

## Acceptance checks

- Verify `tools/arena/pro-ai.patch` applies cleanly from pinned upstream commit `c2c3ab14bff5b0c114bfc470fa34e66441959b5b` on both `.local/upstream` and `.local/win-src`.
- Rebuild Linux native host (`tools/arena/build.sh`), Windows native host (`native.cross_build`), repackage `dist/Last-Heart-Windows.zip` (`native.portable` + `native.check_portable`), and update `dist/Last-Heart-Guest-Prompt.txt`.
- Run full Neon verification: `make test`, `make test-pads`, `make test-desktop-pads`, `make test-classic-room`, full `remote-env` unittest (0 skips), `make bench-pro-ai`, `make bench-hud`, live Linux audio smoke (`tools/arena_window.py audio`), and real Linux ↔ Windows (Wine) rollback rehearsal (`COOP_CHECK_COMMANDS=1 tools/native/wine.sh native`) confirming 0 desyncs.
- Summarize the complete before/after performance hill-climb scorecard.

## Comments

2026-12-14 — All acceptance checks passed end to end:

- **Patch & build parity:** `tools/arena/pro-ai.patch` applied cleanly from pinned upstream `c2c3ab1` on both `.local/upstream` and `.local/win-src`. Both Linux (`melee_source`) and Windows (`melee_source.exe`, clang-cl Release) compiled cleanly with identical build stamp `629db49230aad0ee2656c435`.
- **Portable Windows kit:** `dist/Last-Heart-Windows.zip` verified by `native.check_portable` (`629db49230aad0ee2656c435`, SHA-256 `ba620e6b5ac89e72212803c2e3575c56b5e29bd21c3ca075da170f4c71df9196`). Updated `dist/Last-Heart-Guest-Prompt.txt` to match.
- **Full C++ & Python test suites:** `make test`, `make test-pads`, `make test-desktop-pads`, `make test-classic-room`, and `.local/remote-env/bin/python -m unittest discover -s tests` (218/218 tests, 0 skips) all passed.
- **Live native Linux audio check:** `python3 tools/arena_window.py audio` passed (`PASS quiet Solo menu, music playing and fight effects present`, `PASS audio window`).
- **Real Linux ↔ Windows (Wine) regional rollback rehearsal:** `COOP_CHECK_COMMANDS=1 tools/native/wine.sh native` passed `Check.cmd`, `Join.cmd`, `Report.cmd`, and `PASS native window` on build `629db49230aad0ee2656c435` (`34,507` packets, `153` drops, `80–82 ms` median, `375` rollbacks up to 7 frames, **0 desyncs**), matching all 3 deterministic fight checksums (`ef1d75c8880bb6249167`, `379cc0e1f95877992641`, `2703b34d04e2b91ae517`) while cutting real cross-platform session stalls from **2,081 → 1,256 (-39.6%)** and total duration from **1m59s → 1m39s**.
