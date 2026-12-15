# Eliminate per-step allocations and hash lookups in Pro AI

Status: resolved
Blocked by: 01

## Acceptance checks

Refactor `phillip_ai.cpp` (persisted cleanly in `tools/arena/pro-ai.patch` and applied to `.local/upstream`) so steady-state `observe()`, `run()`'s recurrent-state `feedback` copy, `decode()`, and `Slot::answers` perform zero heap allocations and zero `std::unordered_map<std::string>` hash lookups per step:

- Pre-resolve all observation, feedback, and decode leaf descriptors at `load_policy()` time.
- Coalesce contiguous same-type feedback spans into direct `std::memcpy` transfers.
- Replace per-frame `std::set` / `std::map` item-slot tracking and `Slot::answers` map churn with fixed-capacity structures.
- Prove 100% bit-exact parity against the Issue 01 baseline fingerprints across all models, record before/after benchmark numbers, and pass `make test`.

## Comments

2026-12-14 — Resolved in `tools/arena/pro-ai.patch` against pinned upstream `c2c3ab1`. Policy loading resolves all field names, keeps lexical RNG order and merges adjacent feedback spans. Fox's 3,072 recurrent floats now copy together. Mixed types and normalized uint8 retain scalar conversion. Fixed item storage follows the ABI's `MU_GHOST_ITEMS` (15 in this checkout) and preserves ascending spawn retirement with last-freed-first reuse. Tagged answers cover 60 frames of policy delay, 40 extra, the current poll and a missed poll's predecessor. The job queue reserves enough space for normal operation and can still grow after timeouts.

### Verification

- A temporary C++ allocation counter over 316 non-reset Fox and Falco steps found 41,360 observation and 4,108 decode allocations before, zero in both after 02. Feedback uses resolved offsets and no dynamic containers. Original per-step ORT wrappers still accounted for 7,268 allocations in the surrounding run path after 02. With 03 that count also reached zero. Counts exclude ORT's internal `Run`, loading and resets. Adaptive caller history in `observation.hpp` falls outside the measured functions.
- A separate packed-input and controller fingerprint with seeded, nonconstant noise matched the original, `2db6e5a0a6aaabba`. It exercised duplicate spawns, empty through full item counts, rapid retirement, Nana, Fountain and resets. Further original/final fingerprints matched for repeated polls, adaptive skips, target changes and resets (`bde7cba37ec61e00`), changing 0/40 delay (`c4691890cefd69bd`) and a synthetic custom_v1 polar controller (`20e6085c1d2e44a0`). All six actual files declare the default controller, despite the harness comment.
- `make bench-pro-ai` matched all 11 Issue 01 hashes at the 02 checkpoint. Exit still emitted the known ORT errors until 03. Final `make test` passed the native checks and Python suite (218 tests, 10 skipped). `git diff --check` passed. These are offline results.

### Before and after

Same i9-14900K, packaged ORT and six real models, `-O2 -DNDEBUG`, fixed noise 0.37. Each micro run measured 300 steps after 40 warmups. Each concurrent run measured 240 frames after 30 warmups plus 20 bursts where applicable. **01** is the original published run. **Control** is the per-column median of three fresh runs of the saved original binary. **02** is one intermediate run before binding or thread changes. The host sped up during profiling, so the whole difference from 01 cannot be attributed to this change. The intermediate two-worker results were noisy and sometimes slower. See [03](03-pro-ai-ort-binding.md) for the paired final comparison.

Each micro row gives the mean observation, run and decode times, then total mean, p50, p95, p99 and maximum. All times are µs. The number beside a fighter is the item count.

| Policy · items | Build | Observe / run / decode | Total mean / p50 / p95 / p99 / max | Hash |
|---|---|---|---|---|
| Fox · 0 | 01 | 18.7 / 2504.5 / 1.5 | 2524.7 / 2483.7 / 3621.9 / 4170.2 / 6778.7 | `7a87bc24cc92a845` |
|  | Control | 13.7 / 1257.2 / 0.8 | 1271.6 / 1261.7 / 1349.4 / 1398.8 / 1449.4 |  |
|  | 02 | 0.8 / 1188.0 / 0.1 | 1189.0 / 1166.7 / 1329.3 / 1527.3 / 1679.8 |  |
| Marth · 0 | 01 | 23.1 / 2719.0 / 1.5 | 2743.6 / 2629.5 / 4197.1 / 6399.9 / 7031.7 | `a38732eccabf3785` |
|  | Control | 17.1 / 1228.4 / 0.8 | 1246.7 / 1235.1 / 1321.3 / 1372.5 / 1447.3 |  |
|  | 02 | 1.0 / 1220.4 / 0.1 | 1221.5 / 1216.7 / 1275.4 / 1352.0 / 1440.0 |  |
| Yoshi · 0 | 01 | 21.9 / 2584.4 / 1.3 | 2607.6 / 2518.3 / 3796.6 / 4502.3 / 5088.8 | `b7de4def4fd743a5` |
|  | Control | 17.2 / 1235.3 / 0.7 | 1253.1 / 1241.1 / 1320.5 / 1366.6 / 1405.9 |  |
|  | 02 | 1.0 / 1231.5 / 0.1 | 1232.6 / 1207.8 / 1393.0 / 1660.6 / 1836.9 |  |
| Falco · 0 | 01 | 23.1 / 2611.1 / 1.5 | 2635.7 / 2557.7 / 4173.3 / 5913.9 / 6607.1 | `a37b4c9944ecf7e5` |
|  | Control | 17.0 / 1186.0 / 0.7 | 1203.2 / 1195.3 / 1279.5 / 1302.0 / 1334.3 |  |
|  | 02 | 1.0 / 1229.7 / 0.1 | 1230.8 / 1218.2 / 1329.5 / 1429.6 / 1536.6 |  |
| Falco · 8 | 01 | 25.0 / 2583.8 / 1.4 | 2610.3 / 2553.6 / 3980.6 / 4976.0 / 6105.7 | `a37b4c9944ecf7e5` |
|  | Control | 17.7 / 1204.2 / 0.7 | 1222.7 / 1210.5 / 1299.0 / 1335.2 / 1371.4 |  |
|  | 02 | 1.1 / 1203.4 / 0.1 | 1204.6 / 1198.9 / 1281.6 / 1314.8 / 1340.8 |  |
| Luigi · 8 | 01 | 19.6 / 2548.2 / 1.3 | 2569.2 / 2491.4 / 3660.2 / 6594.3 / 9076.8 | `8132f02d7288c685` |
|  | Control | 14.3 / 1210.9 / 0.8 | 1226.8 / 1195.7 / 1383.2 / 1563.2 / 1591.3 |  |
|  | 02 | 1.0 / 1174.0 / 0.1 | 1175.1 / 1173.5 / 1228.9 / 1244.6 / 1357.0 |  |
| Sheik · 8 | 01 | 19.2 / 2490.5 / 1.4 | 2511.1 / 2501.2 / 3527.6 / 3917.0 / 7389.3 | `bd573442d7d43b43` |
|  | Control | 14.6 / 1206.5 / 0.8 | 1221.2 / 1209.7 / 1301.8 / 1380.3 / 1429.0 |  |
|  | 02 | 1.1 / 1227.8 / 0.1 | 1229.0 / 1201.8 / 1325.1 / 1891.0 / 2407.8 |  |

The concurrent harness reports frame times in µs and seven-frame bursts in ms. Only single Fox reports a frame maximum. Issue 01 omitted that maximum. A blank hash cell repeats the one above.

| Workers | Build | Frame mean / p50 / p95 / p99 | Frame max | Burst mean / p95 / max | Hash |
|---|---|---|---|---|---|
| Fox | 01 | 2572.2 / 2472.6 / 4000.9 / 4610.2 | — | — | `4503ee33b98dca25` |
|  | Control | 1299.6 / 1263.3 / 1469.8 / 1672.9 | 1772.4 | — |  |
|  | 02 | 1356.3 / 1354.5 / 1447.7 / 1469.1 | 1474.7 | — |  |
| Fox + Falco | 01 | 3848.3 / 3865.9 / 5095.8 / 5822.9 | — | 26.53 / 28.00 / 28.46 | `bc4b8c3f66a84125` |
|  | Control | 1888.5 / 1884.3 / 1949.3 / 2002.5 | — | 13.01 / 13.49 / 14.13 |  |
|  | 02 | 2021.0 / 2013.5 / 2178.9 / 2361.6 | — | 18.09 / 18.83 / 18.91 |  |
| Double Fox | 01 | 3233.3 / 3230.2 / 4615.9 / 5132.7 | — | 22.00 / 23.58 / 27.26 | `c82165ff6cd883e5` |
|  | Control | 1747.0 / 1744.2 / 1950.5 / 2095.7 | — | 12.04 / 13.11 / 13.23 |  |
|  | 02 | 2333.2 / 2477.5 / 2546.2 / 2588.1 | — | 11.06 / 11.46 / 11.53 |  |
| Marth + Fox + Falco | 01 | 5600.0 / 5424.1 / 8332.7 / 10917.5 | — | 37.15 / 38.37 / 41.17 | `d3fc3d85a4e6e2c5` |
|  | Control | 2767.1 / 2750.3 / 2898.5 / 2957.9 | — | 19.41 / 20.42 / 21.10 |  |
|  | 02 | 2725.6 / 2713.5 / 2817.1 / 2895.2 | — | 19.15 / 19.28 / 22.32 |  |
