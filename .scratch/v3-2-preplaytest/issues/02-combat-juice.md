# VS Card Team Power Multiplier Badge and v3.1 Audio Stingers

Status: ready-for-agent
Blocked by: none

## Acceptance checks

1. `tools/arena/rules.hpp` exposes a single-source formatting helper for derived `TeamCombat` multipliers (`ATK`, `DEF`, `GIANT`, `METAL`) shared by the VS Matchup Card (`tools/arena/draw.cpp`) and Team Upgrades screen (`tools/arena/market_art.hpp`), showing live stacked power whenever Roguelike relics, Tonics, or Hyper Brawl modify player combat stats.
2. `tools/arena/room_audio.hpp` adds 4 distinct, headroom-safe synth stingers (`tonic`, `synergy`, `twist_alert`, `victory_mvp`) triggered cleanly in `tools/arena/play.cpp` on tonic purchase, synergy unlock (Juggernaut / Last Stand), High-% Blitz / Hyper Brawl VS splash, and Run Victory.
3. `tests/audio.cpp` verifies all cues at 32/44.1/48 kHz with no clipping and clean lock-free voice stealing; `tests/rules.cpp` and `tests/hud.cpp` verify multiplier text accuracy and zero overlap across all 4 resolutions.

## Comments
