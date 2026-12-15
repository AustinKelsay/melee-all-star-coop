# Tighten 60 Hz overlay CPU and vertex cost

Status: ready-for-agent
Blocked by: 01

## Acceptance checks

Use `make bench-hud` profiling results to tighten the hottest per-frame CPU allocations, string formatting, or redundant geometry in `tools/arena/canvas.hpp`, `tools/arena/draw.cpp`, and `tools/arena/meadow.hpp` without altering any rendered pixels or layout:

- Keep only optimizations that produce a verified benchmark improvement on `make bench-hud`.
- Preserve 100% of `tests/hud.cpp` (760 frames) and `tests/canvas.cpp` assertions and visual output.
- Record before/after `bench-hud` numbers in this issue.
