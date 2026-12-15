# Sync patches, rebuild Linux and Windows, and run 0-desync rollback QA

Status: ready-for-agent
Blocked by: 03, 04

## Acceptance checks

- Verify `tools/arena/pro-ai.patch` applies cleanly from pinned upstream commit `c2c3ab14bff5b0c114bfc470fa34e66441959b5b` on both `.local/upstream` and `.local/win-src`.
- Rebuild Linux native host (`tools/arena/build.sh`), Windows native host (`native.cross_build`), repackage `dist/Last-Heart-Windows.zip` (`native.portable` + `native.check_portable`), and update `dist/Last-Heart-Guest-Prompt.txt`.
- Run full Neon verification: `make test`, `make test-pads`, `make test-desktop-pads`, `make test-classic-room`, full `remote-env` unittest (0 skips), `make bench-pro-ai`, `make bench-hud`, live Linux audio smoke (`tools/arena_window.py audio`), and real Linux ↔ Windows (Wine) rollback rehearsal (`COOP_CHECK_COMMANDS=1 tools/native/wine.sh native`) confirming 0 desyncs.
- Summarize the complete before/after performance hill-climb scorecard.
