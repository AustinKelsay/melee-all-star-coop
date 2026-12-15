# Combined v3.2 Rebuild and Real Engine Rehearsals

Status: resolved
Blocked by: 01, 02, 03

## Acceptance checks

1. Clean Linux host (`tools/arena/build.sh`), Windows cross-build (`native.cross_build`), and portable ZIP (`native.portable` + `check_portable.py`) build with one matching build stamp.
2. Real engine rehearsals pass with 0 crashes and 0 desyncs:
   - Roguelike 2.0 combat relics + Giant Brew / Metal Tonic + Juggernaut synergy live in-match.
   - Classic Chaos stages + High-% Blitz (+60% start & honest post-frame carryover subtraction) + Hyper Brawl.
   - Captain Falcon (Wizzrobe) Pro AI live fight with background ONNX pre-warm active.
   - Linux ↔ Windows (Wine) online rollback rehearsal (`tools/native/wine.sh native`).
   - Windows Solo Co-op dual-seat loopback smoke test under Wine (`native.windows.launch_local`).

## Comments

- Windows cross-build caught `<windows.h>`/`rpcndr.h` defining `hyper` as `__int64` on `Twist::hyper` in `tools/arena/play.cpp`; fixed cleanly with `#undef hyper` right after `#include <windows.h>`.
- Rebuilt Linux host, Windows host (`melee_source.exe`), and verified portable ZIP matching build stamp `f3a1d636b37f4821028e8954` (`SHA-256 e3d0d74874219e3b79d6139a504ce0217ed8aca8c128898a28b1c9eb9d6184be`).
- Rehearsal A (Roguelike 2.0 7-fight live run, `COOP_TEST_JOURNEY=roguelike python3 tools/arena_window.py boss-solo`): PASS (`bond`, `charm`, `berserk` Clutch Fang, 5 continues, 6 Sanctuary rooms, 3 goals, clean seed-33812 reset).
- Rehearsal B (Classic Chaos + High-% Blitz & Hyper Brawl on real Melee engine): PASS on Mute City (`stage 10`) + Kongo Jungle (`stage 5`), `sync 1`; Blitz spawned both players at 60% and recorded `classic: carryover game 2 damage 0 0`.
- Rehearsal C (Captain Falcon Wizzrobe Pro AI + Pre-Warm, seed 12): PASS (`cptfalcon_d21_wizzrobe_v1_b50.onnx` pre-warmed in 0.22 s on P1 / 0.25 s on P2 before Fight 1, native 21f reaction, `sync 1`).
- Rehearsal D (Linux ↔ Windows Wine online rollback, `tools/native/wine.sh native`): PASS (`2068` + `8885` matching states/pads, 80–82 ms regional link, 387 drops, 1,113 rollbacks, 33 Sanctuary rollbacks, 0 desyncs).
- Rehearsal E (Windows Solo dual-seat loopback under Wine via `native.windows.launch_local`): PASS (`COOP_SEATS_FILE` 4096 bytes, `solo: P1 GC port 0, Pro partner 20`, clean sibling teardown).
