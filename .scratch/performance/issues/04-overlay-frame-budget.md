# Tighten 60 Hz overlay CPU and vertex cost

Status: resolved
Blocked by: 01

## Acceptance checks

Use `make bench-hud` profiling results to tighten the hottest per-frame CPU allocations, string formatting, or redundant geometry in `tools/arena/canvas.hpp`, `tools/arena/draw.cpp`, and `tools/arena/meadow.hpp` without altering any rendered pixels or layout:

- Keep only optimizations that produce a verified benchmark improvement on `make bench-hud`.
- Preserve 100% of `tests/hud.cpp` (760 frames) and `tests/canvas.cpp` assertions and visual output.
- Record before/after `bench-hud` numbers in this issue.

## Comments

2026-12-14 — Resolved cleanly across `tools/arena/canvas.hpp`, `tools/arena/select.hpp`, `tools/arena/sanctuary.hpp`, and `tools/arena/meadow.hpp`:
- Cached static starfield coordinates + `sin(i)`/`cos(i)` table, mountain ridges, and 108 pine silhouettes once in `Canvas::landscape()` (replacing 190 `std::sin()` calls per frame with 1 `sin/cos` pair via angle addition) and replaced 8-segment circles on ~1 px stars with 4-vertex quads.
- Batched `fighter_grid()` in `select.hpp` so all 26 plates/labels render in one font pass followed by the 26 stock icons, cutting draw calls from 57 → 32.
- Adapted `ellipse()` and `bullseye()` segment counts to screen radius and precomputed the 42-segment ground interaction ring `cos/sin` table in `meadow.hpp`.

### Before and after (`make bench-hud`, 250 frames/screen, `-O2 -DNDEBUG`)

| Screen (1280×720) | Baseline mean / p95 µs | Final mean / p95 µs | Speedup | Baseline vtx / idx / cmds | Final vtx / idx / cmds |
|---|---:|---:|---:|---:|---:|
| `combat_hud` | 2.5 / 2.5 | 2.5 / 2.5 | — | 588 / 1122 / 5 | 588 / 1122 / 5 |
| `rules_sheet` | 40.0 / 46.0 | 27.2 / 27.3 | 32.0% | 9582 / 33309 / 1 | 7494 / 22869 / 1 |
| `vs_card` | 34.3 / 36.1 | 22.2 / 22.2 | 35.3% | 8176 / 27474 / 17 | 6088 / 17034 / 17 |
| `results_board` | 9.5 / 14.2 | 8.7 / 8.8 | 8.4% | 2252 / 6414 / 5 | 2252 / 6414 / 5 |
| `route_map` | 37.3 / 39.4 | 24.8 / 24.9 | 33.5% | 8786 / 29265 / 4 | 6698 / 18825 / 4 |
| `sanctuary_walk` | 61.7 / 92.0 | 36.8 / 37.1 | 40.4% | 10832 / 42084 / 9 | 9028 / 34278 / 9 |
| `select_grid` | 61.3 / 78.2 | 29.4 / 29.6 | 52.0% | 10524 / 32022 / 57 | 8436 / 21582 / 32 |
| `roguelike_market` | 40.5 / 46.6 | 27.5 / 27.6 | 32.1% | 9948 / 33228 / 1 | 7860 / 22788 / 1 |
| **8-screen average (720p)** | **35.9 µs** | **22.4 µs** | **37.6%** | — | — |
| **8-screen average (1080p)** | **32.2 µs** | **23.0 µs** | **28.6%** | — | — |

Verification: `make test-hud` (`PASS 760 headless overlay frames at four resolutions`) and `build/test-canvas` (`PASS button and Rules vertices at 4:3 and 16:9, pad and keyboard`) passed.
