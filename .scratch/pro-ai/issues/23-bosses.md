# Coordinate trained rivals and offer optional RL bosses

Status: resolved
Blocked by: none

## Player outcome

Trained rivals can cover separate lanes without dropping an airborne target. Players who opt in can face matchup policies against a Captain, in the finale or after confirmed Enrage.

## Acceptance checks

Check lane splits, recovery, corrections and followers. Verify isolated pack publication, mutual launch agreement, seat selection, fallback and the Linux patch build.

## Verification on 2026-12-19

- Initial failures covered missing rival frame history, absent pack installer, wrong policy selection, missing boss seat rules and missing Setup controls.
- Both patch stacks applied to temporary indexes at pinned c2c3ab1. The two affected source files in each ignored host cache match the new patches. `bash tools/arena/build.sh` linked Linux melee_source successfully. Windows clang-cl syntax checks passed on source_host, phillip_ai, play, probe and slippi_arena. Upstream warnings remain. No Windows packaging.
- `PATH="$PWD/.local/remote-env/bin:$PATH" make test` passed all C++ checks and 276 Python tests. The ONNX transition fixture used a local Fox imitation model and an intentionally invalid heavy model. It checked prewarming, repeated samples, fallback through Enrage and changes between 18 and 21 frames. Downloads used memory fixtures.
- `make -j2 test-pads test-classic-room` passed with 88 PASS lines including simulated paired rooms with reversed seats, corrected predictions, Enrage and finales. `make bench-pro-ai` passed the existing fixed-noise hashes. `make pro-ai-check` verified base and Plus. The career database digest stayed unchanged. `git diff --check` passed.
- [Pack contents and usage](../../../docs/pro-ai.md#optional-rl-boss-pack) cover 19 distinct matchups for 285,599,523 bytes. Installation opts in through Setup. Legacy invitations cannot negotiate the capability and keep it off. Route timing still describes the general model. A broad RL policy can add three frames. The installed RL weights, real partner play, two-machine rollback, and Windows execution still need playtesting. No live model downloads were made.

## Files changed

- [Makefile](../../../Makefile)
- [docs/adr/0005-trained-fighters.md](../../../docs/adr/0005-trained-fighters.md)
- [docs/pro-ai.md](../../../docs/pro-ai.md)
- [src/setup.hpp](../../../src/setup.hpp)
- [tests/bench_pro_ai.cpp](../../../tests/bench_pro_ai.cpp)
- [tests/classic_room.cpp](../../../tests/classic_room.cpp)
- [tests/launcher_ui.cjs](../../../tests/launcher_ui.cjs)
- [tests/partner.cpp](../../../tests/partner.cpp)
- [tests/roster_prompt.cpp](../../../tests/roster_prompt.cpp)
- [tests/test_launcher.py](../../../tests/test_launcher.py)
- [tests/test_pro_ai.py](../../../tests/test_pro_ai.py)
- [tests/test_windows.py](../../../tests/test_windows.py)
- [tools/arena/host.patch](../../../tools/arena/host.patch)
- [tools/arena/partner.hpp](../../../tools/arena/partner.hpp)
- [tools/arena/play.cpp](../../../tools/arena/play.cpp)
- [tools/arena/play.sh](../../../tools/arena/play.sh)
- [tools/arena/pro-ai.patch](../../../tools/arena/pro-ai.patch)
- [tools/arena/pro_plan.hpp](../../../tools/arena/pro_plan.hpp)
- [tools/arena/probe.cpp](../../../tools/arena/probe.cpp)
- [tools/arena/probe.hpp](../../../tools/arena/probe.hpp)
- [tools/arena/rules_text.hpp](../../../tools/arena/rules_text.hpp)
- [tools/launcher/config.py](../../../tools/launcher/config.py)
- [tools/launcher/server.py](../../../tools/launcher/server.py)
- [tools/launcher/session.py](../../../tools/launcher/session.py)
- [tools/launcher/ui/index.html](../../../tools/launcher/ui/index.html)
- [tools/native/pro_ai.py](../../../tools/native/pro_ai.py)
- [tools/native/windows.py](../../../tools/native/windows.py)
- [tools/native/windows/Models.cmd](../../../tools/native/windows/Models.cmd)
