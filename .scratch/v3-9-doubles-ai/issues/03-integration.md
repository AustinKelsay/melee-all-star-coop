# Spike C — Doubles AI controls and guide

Status: resolved
Blocked by: none

Expose both Run settings, RL Bosses+, the local speed test and heavy model preferences. Check focused help, Solo tactics, HUD, guide and isolated launcher flows at both target sizes. Leave release packaging and native host builds to the release pass.

## Verification on 2026-12-19

- The new catalog and version checks failed on the previous labels and version. The initial full run exposed a same-size Python stub rewrite in the Linux mount test. Disabling bytecode writes for those disposable subprocesses fixed the stale result.
- `PATH="$PWD/.local/remote-env/bin:$PATH" make test` passed C++, rehearsal and 305 Python tests with zero skips. `make test-hud` passed 2,380 headless frames across six sizes. `python3 tools/build_guide.py --check` passed 12 pages and 51 asset references. Pages 8 and 12 also fit the print layout in Chromium.
- `verify_harness.py` launch, doctor, launcher-lobby, career-records, setup-and-packs and cleanup passed. All three summaries reported zero console errors and zero viewport clipping. The 91 preserved artifacts include 27 PNGs at each of 1040×760 and 1280×800. Run ID `spike-c-1797717320`.
- `make pro-ai-check` verified Base, Plus and Core locally. The local Core speed test saved 4.86 ms average and 6.13 ms p95 (Safe). The harness intercepted the Bosses+ install request. DOM fixtures covered progress, completion and Caution. No expansion download or real expansion gameplay, physical pad, remote or Windows runtime test.
- No release packaging or host rebuild. The launcher reports a build mismatch until the native version includes the Rules copy. `python3 tools/next.py` and `git diff --check` passed.

## Changed files
- [.agents/skills/verify-last-heart/features/launcher-lobby.md](../../../.agents/skills/verify-last-heart/features/launcher-lobby.md)
- [.agents/skills/verify-last-heart/features/pro-ai-and-packs.md](../../../.agents/skills/verify-last-heart/features/pro-ai-and-packs.md)
- [.agents/skills/verify-last-heart/scripts/verify_harness.py](../../../.agents/skills/verify-last-heart/scripts/verify_harness.py)
- [README.md](../../../README.md)
- [docs/guide/guide.html](../../../docs/guide/guide.html)
- [docs/play.md](../../../docs/play.md)
- [docs/pro-ai.md](../../../docs/pro-ai.md)
- [tests/hud.cpp](../../../tests/hud.cpp)
- [tests/launcher_ui.cjs](../../../tests/launcher_ui.cjs)
- [tests/test_launcher.py](../../../tests/test_launcher.py)
- [tests/test_native.py](../../../tests/test_native.py)
- [tests/test_updater.py](../../../tests/test_updater.py)
- [tools/arena/rules_text.hpp](../../../tools/arena/rules_text.hpp)
- [tools/launcher/modes.py](../../../tools/launcher/modes.py)
- [tools/launcher/ui/index.html](../../../tools/launcher/ui/index.html)
- [tools/launcher/updater.py](../../../tools/launcher/updater.py)
