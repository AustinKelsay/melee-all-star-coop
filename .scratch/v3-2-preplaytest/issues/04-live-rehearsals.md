# Combined v3.2 Rebuild and Real Engine Rehearsals

Status: ready-for-agent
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
