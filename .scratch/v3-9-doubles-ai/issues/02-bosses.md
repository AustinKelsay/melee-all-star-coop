# Spike B — Boss matchup expansion, Run settings and AI speed test

Status: resolved
Blocked by: none

Keep Core intact. Verify the optional layer, preserve older codes and career records, and freeze the common model tier and heavy policy decision before online play. Test both platforms' launch settings, the real Linux inference path and offline fixtures.

## Audit notes

- Core stays at 7 files and 19 matchups. Bosses+ contains 35 d18 policies and one d21 Wizzrobe policy, 827,436,219 bytes. It adds 24 new matchups and 12 lighter alternatives. The combined 43 files have distinct catalog hashes, cover 43 matchups and total 1,113,035,742 bytes. [Coverage table](../../../docs/pro-ai.md#rl-bosses-and-the-speed-test) and [pinned file list](../../../tools/native/pro_ai.py#L29).
- Heavy off skips heavy RL on selection and warmup. The three RL matchups lost are Fox and Marth against Luigi and Falcon against Fox. Keep the existing 21-frame Falcon imitation policy to preserve the Plus roster. Warm only relevant matchups for the two locked picks. The launcher stays conservative until a heavy test passes or the player overrides it.
- The Run Code v3 payload is v2 plus two choice bytes before the twist mask. Bosses, Off, All use 0, 1, 2. Standard, Chill, Fast use 0, 1, 2. Only nondefault AI rules require v3, native fields 13 and 14 (field 12 uses `std` when otherwise empty), and v11 career lines (v10 plus both indices). History and replay recover both rules. Legacy Run Code fixtures verify identical bytes.
- The launcher's hello advertises `boss_tier` and `heavy_ok`. Launch carries the minimum tier and logical AND, both disabled for Off or untrained fights. The existing boolean fields remain. Both seats freeze the values and the game hashes the AI rules and actual capabilities in its setup digest. A legacy hello allows at most Core with heavy RL off.
- `POST /api/install-bosses-plus` starts an explicit install after Core. Track `boss_plus_models`, `boss_plus_install`, `boss_tier` and `mutualBossTier`. `POST /api/bench-ai` returns the updated snapshot. The `ai_bench` object holds `ms`, `p95Ms`, `testedAt` (Unix seconds), `heavyTested` and `heavySafe`. Use `POST /api/prefs` with `heavy_ai` set to `auto`, `on` or `off`. Read `allow_heavy_ai` and `mutualHeavyOk` for the effective decisions. No inference timing decisions run during a campaign.

## Files changed

- `.` — [Makefile](../../../Makefile)
- `docs` — [pro-ai.md](../../../docs/pro-ai.md)
- `src` — [pair.hpp](../../../src/pair.hpp), [run.cpp](../../../src/run.cpp), [run.hpp](../../../src/run.hpp), [setup.hpp](../../../src/setup.hpp)
- `tests` — [bench_pro_ai.cpp](../../../tests/bench_pro_ai.cpp), [classic.cpp](../../../tests/classic.cpp), [classic_room.cpp](../../../tests/classic_room.cpp), [no_policy.cpp](../../../tests/no_policy.cpp), [partner.cpp](../../../tests/partner.cpp), [rules.cpp](../../../tests/rules.cpp), [setup.cpp](../../../tests/setup.cpp), [test_launcher.py](../../../tests/test_launcher.py), [test_native.py](../../../tests/test_native.py), [test_pro_ai.py](../../../tests/test_pro_ai.py), [test_records.py](../../../tests/test_records.py), [test_windows.py](../../../tests/test_windows.py)
- `tools/arena` — [observation.hpp](../../../tools/arena/observation.hpp), [partner.hpp](../../../tools/arena/partner.hpp), [play.cpp](../../../tools/arena/play.cpp), [play.hpp](../../../tools/arena/play.hpp), [play.sh](../../../tools/arena/play.sh), [pro-ai.patch](../../../tools/arena/pro-ai.patch), [pro_plan.hpp](../../../tools/arena/pro_plan.hpp), [probe.cpp](../../../tools/arena/probe.cpp), [probe.hpp](../../../tools/arena/probe.hpp), [rules_text.hpp](../../../tools/arena/rules_text.hpp)
- `tools/launcher` — [__main__.py](../../../tools/launcher/__main__.py), [config.py](../../../tools/launcher/config.py), [modes.py](../../../tools/launcher/modes.py), [server.py](../../../tools/launcher/server.py), [session.py](../../../tools/launcher/session.py)
- `tools/launcher/ui` — [index.html](../../../tools/launcher/ui/index.html)
- `tools/native` — [invite.py](../../../tools/native/invite.py), [pro_ai.py](../../../tools/native/pro_ai.py), [windows.py](../../../tools/native/windows.py)
- `tools/native/windows` — [Models.cmd](../../../tools/native/windows/Models.cmd)
- `tools` — [records.py](../../../tools/records.py)

## Verification on 2026-12-19

- The first v3 round-trip test failed against the prior encoder. The final `PATH="$PWD/.local/remote-env/bin:$PATH" make test` passed C++, rehearsal, 2,332 headless HUD frames at six sizes, and 304 Python tests with no skips. The launcher exercised two WebRTC peers with synthetic game launches across two Runs.
- `make test-classic-room` passed 48 paired simulations. All 32 generated v11 lines across the new Off/Fast and All/Chill cases parsed successfully.
- `make pro-ai-check` verified base, Plus and Core and audited the combined catalog. Bosses+ used mocked downloads only. Actual expansion model loading remains untested.
- Reversed the previous patch in the Linux build cache and verified forward and reverse application of the revised patch. `bash tools/arena/build.sh` linked the pinned Linux host with the existing third-party SlippiGame.h typedef warning. The host version stamp matches the source.
- The real speed test initially hung during host teardown. Using the game host's normal process exit fixed it. The final local HTTP test ran Fox v6.2 and saved 4.35 ms mean and 5.68 ms p95 to isolated preferences. A separate run measured 7.12 ms and 10.30 ms. These are single-policy measurements under different system loads.
- Windows clang-cl syntax checks passed for the game entry point, Phillip, Arena, probe and play. No Windows runtime, remote match, physical controllers or full-pack download tested. `git diff --check` and `python3 tools/next.py` passed.
