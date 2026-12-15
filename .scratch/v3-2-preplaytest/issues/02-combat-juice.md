# VS Card Team Power Multiplier Badge and v3.1 Audio Stingers

Status: resolved
Blocked by: none

## Acceptance checks

1. `tools/arena/rules.hpp` exposes a single-source formatting helper for derived `TeamCombat` multipliers (`ATK`, `DEF`, `GIANT`, `METAL`) shared by the VS Matchup Card (`tools/arena/draw.cpp`) and Team Upgrades screen (`tools/arena/market_art.hpp`), showing live stacked power whenever Roguelike relics, Tonics, or Hyper Brawl modify player combat stats.
2. `tools/arena/room_audio.hpp` adds 4 distinct, headroom-safe synth stingers (`tonic`, `synergy`, `twist_alert`, `victory_mvp`) triggered cleanly in `tools/arena/play.cpp` on tonic purchase, synergy unlock (Juggernaut / Last Stand), High-% Blitz / Hyper Brawl VS splash, and Run Victory.
3. `tests/audio.cpp` verifies all cues at 32/44.1/48 kHz with no clipping and clean lock-free voice stealing; `tests/rules.cpp` and `tests/hud.cpp` verify multiplier text accuracy and zero overlap across all 4 resolutions.

## Comments

- The VS badge above the portraits and the Team Upgrades subtitle use the same opening TeamCombat values as the setup block. Neutral teams have no badge. Sanctuary Team Stats also shows the build after shopping and previews Heart votes.
- Confirmed tonic purchases and first synergy unlocks use distinct cues. Blitz and Hyper alert once per attempt, including continues. Full Run victory plays once. A seeded 25-fight Solo controller test covers both brews, both synergies, pending votes, held screens and a retry.
- Passed `PATH="$PWD/.local/remote-env/bin:$PATH" make -j4 test test-pads test-desktop-pads test-classic-room` with 229 Python tests, 1,054 HUD frames, 44 simulated room cases and five desktop input scenarios. Stacked builds passed label spacing and clipping checks at 640×480, 960×720, 896×504, 1152×648, 1280×720 and 1920×1080.
- All 19 cues passed float and signed 16-bit checks at 32/44.1/48 kHz. Four simultaneous replacements matched fresh voices after the 3 ms fade and peaked below 14% of full scale in the stress test. `git diff --check` and `python3 tools/next.py` passed. Offline tests only. No live listening, hardware or remote session, upstream build or Windows rebuild.
