# Keep confirmed Classic records

Status: resolved

Blocked by: 07

## Acceptance checks

Record best runs, teamwork milestones and totals using confirmed Play events. Expose records to the player. Avoid duplicate credits. Keep private data and network play independent.

## Comments

- Added an explicit post-commit record line for unassisted Classic play. The Linux launcher registers one source per qualifying Solo, shared-screen or native host session. The next eligible launch or `make records` imports complete events, even after a previous crash. The lobby summary and CLI use the same ledger. See [Classic records](../../../docs/records.md).
- `PYTHONPATH=tools python3 -m unittest discover -s tests -p test_records.py` passed six tests. Covered two seats, duplicate and copied logs, a torn last line, incremental reads, erased source logs, unregistered rooms, incomplete sequences, new lobby rules, retries, continues, milestones, bests and legacy import disagreement.
- Imported the first physical Solo clear from two matching prior-build client logs. Repeated import and `make records` showed one seven-fight clear, three wins together, one bonus Heart and three milestones. Private logs and the SQLite file stay under ignored storage.
- This verification covers local storage and recorded Solo evidence. Physical two-computer play remains on the native playtest ticket. The Windows guest does not store a career in this version.

### Campaign and guest extension, 2026-12-19

All three campaigns now share confirmed career credit. Linux and Windows register the visible local seat only. Online peers log the same results with an independent guest flag and read their own local gallery and sky. The next eligible launch, Career view or records report collects complete lines. Replaying a seed starts a fresh Run and leaves path and shop decisions to the players.

- The v10 event retains all 23 v9 numeric fields, allows zero modifiers and adds campaign (Classic 0, Adventure 1, Roguelike 2), guest (0 or 1) and the 16-bit winning inventory. Fighter IDs are both -1 until a clear. Only a Roguelike victory carries gear. The existing variable-width SQLite payload needs no migration.
- Lobby bits 0–5 and finale bits 6–8 retain their meanings. Trailblazer uses bit 9 and Buildcraft bit 10. Fight goals drive Teamwork and Double Act independently of path payouts.
- `PATH="$PWD/.local/remote-env/bin:$PATH" make test` passed 271 Python tests with zero skips, the offline C++ suites and 2,278 headless HUD frames at six resolutions. `make test-pads` and `make test-classic-room` passed, including separate guest and host walls and rejection of disputed results. A disposable harness fed seven confirmed wins per campaign and seat through the C++ commit function and Python collector. Events matched except for the guest bit and the winning bag decoded correctly.
- `bwrap --ro-bind / / -- python3 tools/records.py` reported 75 wins, two clears and 13 bonus Hearts. The database and sky checksums stayed unchanged. Windows launch tests mocked process creation. Native binary rebuilds, physical controllers and two-computer play were outside this check.

#### Files changed for this extension

- `.scratch/campaign/issues/` — [`10-records.md`](../../../.scratch/campaign/issues/10-records.md)
- Repository root — [`README.md`](../../../README.md)
- `docs/` — [`game-brief.md`](../../../docs/game-brief.md), [`play.md`](../../../docs/play.md), [`records.md`](../../../docs/records.md)
- `src/` — [`awards.hpp`](../../../src/awards.hpp), [`run.hpp`](../../../src/run.hpp)
- `tests/` — [`awards.cpp`](../../../tests/awards.cpp), [`classic_room.cpp`](../../../tests/classic_room.cpp), [`controllers.cpp`](../../../tests/controllers.cpp), [`desktop.cpp`](../../../tests/desktop.cpp), [`hud.cpp`](../../../tests/hud.cpp), [`launcher_ui.cjs`](../../../tests/launcher_ui.cjs), [`results.cpp`](../../../tests/results.cpp), [`test_journey_commands.py`](../../../tests/test_journey_commands.py), [`test_launcher.py`](../../../tests/test_launcher.py), [`test_native.py`](../../../tests/test_native.py), [`test_records.py`](../../../tests/test_records.py), [`test_windows.py`](../../../tests/test_windows.py)
- `tools/arena/` — [`draw.cpp`](../../../tools/arena/draw.cpp), [`gallery.hpp`](../../../tools/arena/gallery.hpp), [`medal_text.hpp`](../../../tools/arena/medal_text.hpp), [`play.cpp`](../../../tools/arena/play.cpp), [`play.sh`](../../../tools/arena/play.sh), [`probe.cpp`](../../../tools/arena/probe.cpp), [`result_prompt.hpp`](../../../tools/arena/result_prompt.hpp), [`rules_text.hpp`](../../../tools/arena/rules_text.hpp), [`select.hpp`](../../../tools/arena/select.hpp), [`sky.hpp`](../../../tools/arena/sky.hpp), [`view.hpp`](../../../tools/arena/view.hpp)
- `tools/` — [`arena_window.py`](../../../tools/arena_window.py), [`campaign_guide.py`](../../../tools/campaign_guide.py), [`full_classic.py`](../../../tools/full_classic.py), [`pro_replay.py`](../../../tools/pro_replay.py), [`records.py`](../../../tools/records.py)
- `tools/desktop/` — [`menu.hpp`](../../../tools/desktop/menu.hpp)
- `tools/launcher/` — [`modes.py`](../../../tools/launcher/modes.py), [`session.py`](../../../tools/launcher/session.py)
- `tools/launcher/ui/` — [`index.html`](../../../tools/launcher/ui/index.html)
- `tools/native/` — [`windows.py`](../../../tools/native/windows.py)
