# Build deterministic Pro AI and overlay benchmark harnesses

Status: resolved
Blocked by: none

## Acceptance checks

Run `make bench-pro-ai` and `make bench-hud` headlessly without a controller or visible window.

- `bench-pro-ai` exercises the real `phillip_ai.cpp` code against real `libonnxruntime.so` and real `.onnx` policies (covering both default and `custom_v1` models, with and without items, plus 1-AI, 2-AI rival, shared-policy double-Fox, and 3-AI Solo+partner concurrent worker bursts).
- Reports `observe`, `run`, `decode`, and total per-step latency (`mean`, `p50`, `p95`, `p99`, `max` in µs) plus multi-AI burst time.
- Emits a bit-exact deterministic output fingerprint (`MELEE_PRO_AI_FIXED_NOISE=0.37`) across every benchmarked policy so later optimizations can prove zero output drift.
- `bench-hud` exercises the real overlay suite (`draw.cpp` + `canvas.hpp` + `meadow.hpp`) at 1280×720 and 1920×1080, reporting per-screen CPU µs/frame, vertex counts, and draw-call counts.
- Baseline numbers and parity fingerprints are recorded in this issue.

## Comments

2026-12-14 — Baseline captured on Intel Core i9-14900K (24 cores / 32 threads, 36 MB L3, AVX2) with `-O2 -DNDEBUG`, `MELEE_PRO_AI_FIXED_NOISE=0.37`, real `libonnxruntime.so`, and all 6 ONNX models in `.local/pro-ai-plus/ProAI/`.

### Pro AI Baseline (`make bench-pro-ai`)

Single-step micro-benchmark (300 steps after 40 warmup):
- `fox_d18_imitation_v3.onnx` (0 items): `obs=18.7`, `run=2504.5`, `dec=1.5` | `mean=2524.7`, `p50=2483.7`, `p95=3621.9`, `p99=4170.2`, `max=6778.7 µs` | `hash=7a87bc24cc92a845`
- `marth_d18_imitation_v3.onnx` (0 items): `obs=23.1`, `run=2719.0`, `dec=1.5` | `mean=2743.6`, `p50=2629.5`, `p95=4197.1`, `p99=6399.9`, `max=7031.7 µs` | `hash=a38732eccabf3785`
- `yoshi_d18_imitation_v3.onnx` (0 items): `obs=21.9`, `run=2584.4`, `dec=1.3` | `mean=2607.6`, `p50=2518.3`, `p95=3796.6`, `p99=4502.3`, `max=5088.8 µs` | `hash=b7de4def4fd743a5`
- `falco_d18_mang0_v1.onnx` (0 items): `obs=23.1`, `run=2611.1`, `dec=1.5` | `mean=2635.7`, `p50=2557.7`, `p95=4173.3`, `p99=5913.9`, `max=6607.1 µs` | `hash=a37b4c9944ecf7e5`
- `falco_d18_mang0_v1.onnx` (8 items): `obs=25.0`, `run=2583.8`, `dec=1.4` | `mean=2610.3`, `p50=2553.6`, `p95=3980.6`, `p99=4976.0`, `max=6105.7 µs` | `hash=a37b4c9944ecf7e5`
- `luigi_d18_rapmonster_v1_b50.onnx` (8 items): `obs=19.6`, `run=2548.2`, `dec=1.3` | `mean=2569.2`, `p50=2491.4`, `p95=3660.2`, `p99=6594.3`, `max=9076.8 µs` | `hash=8132f02d7288c685`
- `sheik_d18_jmook_v1_b50.onnx` (8 items): `obs=19.2`, `run=2490.5`, `dec=1.4` | `mean=2511.1`, `p50=2501.2`, `p95=3527.6`, `p99=3917.0`, `max=7389.3 µs` | `hash=bd573442d7d43b43`

End-to-end multi-slot concurrent (`phillip_ai::act`, 240 frames + 20 × 7-frame rollback bursts):
- `1-AI Fox`: `mean=2572.2`, `p50=2472.6`, `p95=4000.9`, `p99=4610.2 µs` | `hash=4503ee33b98dca25`
- `2-AI Fox+Falco`: `mean=3848.3`, `p50=3865.9`, `p95=5095.8`, `p99=5822.9 µs` | `7f-burst mean=26.53`, `p95=28.00`, `max=28.46 ms` | `hash=bc4b8c3f66a84125`
- `2-AI Double-Fox`: `mean=3233.3`, `p50=3230.2`, `p95=4615.9`, `p99=5132.7 µs` | `7f-burst mean=22.00`, `p95=23.58`, `max=27.26 ms` | `hash=c82165ff6cd883e5`
- `3-AI Marth+Fox+Falco`: `mean=5600.0`, `p50=5424.1`, `p95=8332.7`, `p99=10917.5 µs` | `7f-burst mean=37.15`, `p95=38.37`, `max=41.17 ms` | `hash=d3fc3d85a4e6e2c5`

Also uncovered a real latent shutdown ordering bug: `dlopen("libonnxruntime.so")` registers DSO destructors after static `g_shutdown`, so `libonnxruntime.so` tears down while `Slot::worker` threads are still running, emitting `ExecuteKernel: GetElementType is not implemented` on exit.

### Overlay Baseline (`make bench-hud`)

1280×720 (AVG `35.9 µs/frame`) / 1920×1080 (AVG `32.2 µs/frame`):
- `combat_hud`: `2.5 µs` (`588–608 vtx`, `5 cmds`)
- `rules_sheet`: `40.0–40.8 µs` (`9582–9900 vtx`, `1 cmd`)
- `vs_card`: `34.3–34.9 µs` (`8176–8384 vtx`, `17 cmds`)
- `results_board`: `9.3–9.5 µs` (`2252–2292 vtx`, `5 cmds`)
- `route_map`: `37.3–38.1 µs` (`8786–9090 vtx`, `4 cmds`)
- `sanctuary_walk`: `48.7–61.7 µs` (`10832–11048 vtx`, `9 cmds`)
- `select_grid`: `42.9–61.3 µs` (`10524–10868 vtx`, `57 cmds`)
- `roguelike_market`: `40.5 µs` (`9948–10092 vtx`, `1 cmd`)
