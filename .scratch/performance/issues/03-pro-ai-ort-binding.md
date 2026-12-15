# Reuse ONNX Runtime tensors and tune multi-AI concurrency

Status: resolved
Blocked by: 02

## Acceptance checks

Eliminate per-step ONNX Runtime wrapper churn and unnecessary lock contention in `phillip_ai.cpp` (persisted cleanly in `tools/arena/pro-ai.patch`):

- Reuse persistent `OrtMemoryInfo*` and pre-bound input/output `OrtValue*` wrappers directly over `Buffers::in` / `Buffers::out` (eliminating per-step `CreateCpuMemoryInfo`, `CreateTensorWithDataAsOrtValue`, `ReleaseValue`, and redundant output `memcpy`).
- Avoid holding global `g_mutex` while waiting on a single slot's condition variable in `act()`.
- Benchmark ORT session options (`intra_op_num_threads`, spinning, memory pattern, shared-session vs per-slot contention under 2-AI and 3-AI workloads) and keep only changes that measurably improve p50/p95/p99 or multi-AI burst time.
- Prove 100% bit-exact parity against the Issue 01 baseline fingerprints across all models, record before/after benchmark numbers, and pass `make test`.

## Comments

2026-12-14 — Resolved in `tools/arena/pro-ai.patch`. Each worker or speed check owns its CPU memory info, tensor wrappers, name arrays and backing storage. Same-policy resets clear data without rebinding. Policy changes release wrappers before resizing storage. ORT writes directly into the output buffers. Slot callers serialize per seat, while the catalog lock covers runtime setup and policy selection only. Shutdown stops and joins workers and the speed check, releases bindings and sessions, then releases the environment. Downloads retain independent cleanup even if ORT never loads.

### Profiling and tuning

- A temporary timing build measured the first 300 Fox steps in three blocks of 100. ORT `Run` averaged 2,373.9 µs, feedback 63.6 µs, input setup 1.6 µs and output handling plus release 2.3 µs. A separate ORT trace attributed 416,061 of 594,048 µs of summed node time (70.0%) to Gemm. Node profiling adds overhead.
- The caller submits slots sequentially. Workers do inference outside the global lock. Three distinct policies took roughly 2.6 ms of thread CPU each in about 2.7 ms wall time in a quieter sample, showing overlap. Three ~21 MB model files exceed 36 MB of shared L3 in aggregate. The Gemm profile, faster shared Fox pair and overlapping busy workers suggest cache and memory bandwidth pressure. File sizes are a proxy, and hardware counters were unavailable. The original 5.6 ms is load-sensitive. It did not reproduce consistently, even with the unmodified binary.
- Temporary trials with bound tensors used the median of three interleaved runs per setting. The following values give mean frame times for 1, 2 distinct, 2 shared and 3 workers in µs, then the three-worker tail and burst. All configurations in this table matched the four concurrent fingerprints.

| Intra-op / spin | Fox / pair / shared / trio | Trio p95 / p99 µs | Trio burst mean / p95 / max ms |
|---|---|---|---|
| 1 / default | 1182.7 / 1808.7 / 1774.1 / 2698.8 | 2916.5 / 2969.7 | 18.59 / 18.93 / 18.99 |
| 2 / default | 816.0 / 1466.0 / 1178.6 / 2479.7 | 2569.8 / 2598.5 | 17.43 / 17.99 / 18.07 |
| 2 / off | 839.6 / 1487.2 / 1260.9 / 2451.7 | 2539.5 / 2606.6 | 17.22 / 17.86 / 17.89 |
| 3 / default | 667.3 / 1432.2 / 1108.5 / 2447.8 | 2634.8 / 2854.5 | 16.46 / 16.86 / 17.12 |
| 3 / off | 741.3 / 1449.4 / 1411.8 / 2623.8 | 3013.5 / 3214.8 | 17.93 / 18.41 / 19.0 |

Kept two intra-op threads for light AVX sessions at 16+ logical CPUs. This improved median p95 and p99 across all four workloads against one thread. Three helped average bursts but had worse three-worker tails than two. Spin-off hurt single and shared Fox. The threshold is conservative and only the 32-thread machine was measured. Large, non-AVX and smaller-machine budgets are unchanged.

Initial one-off screens before binding gave three-worker mean bursts of 19.08 ms at one thread, 19.90 ms at four, 20.90 ms with explicit sequential execution and spinning off, 19.89 ms without memory patterns, 18.82 ms without the CPU arena and 18.80 ms without prepacking. Neither of the latter two improved burst p95. Splitting sessions slowed Double Fox from 1726.4 to 1873.2 µs/frame. With bound tensors and two threads, process affinity trials gave 17.50 ms on separate performance cores, 26.02 ms on efficiency cores and 17.09 ms unrestricted. Kept shared sessions, default execution and memory settings, and OS scheduling. No tested thread count changed the 11 hashes in full runs.

### Verification

- Registering cleanup immediately after `CreateEnv` alone reproduced the three `GetElementType` errors. ORT also initializes types lazily. A second, idempotent guard after the first successful inference runs before their destructors. Three final `make bench-pro-ai` runs had empty stderr and all 11 hashes matched Issue 01 every time. The original failed shutdown in the paired trials.
- A temporary test blocked policy loading until the first answer was due. Another thread could acquire the global mutex during that wait only in the new build. The extra controller, adaptive and delay cases passed Clang AddressSanitizer and UndefinedBehaviorSanitizer with leak detection disabled.
- The allocation and additional parity checks are in [02](02-pro-ai-zero-alloc.md). `make test` passed native and Python suites (218 tests, 10 skipped). Clang C++17 syntax checking passed with warnings confined to upstream headers. `git diff --check` and `git apply --check --reverse ../../tools/arena/pro-ai.patch` passed. Applying the source hunk to the pinned revision in a temporary index reproduced the working file byte for byte. Reversing it left no diff.
- Linux headless only. No Windows build, game, network or peer desync test. Seven consecutive catch-up frames still exceed one 16.67 ms display interval at the three-worker median. A normal three-worker frame fits with about 14.2 ms left for all other work.

### Before and after

Same i9-14900K, packaged ORT and six local models, `-O2 -DNDEBUG`, fixed noise 0.37. **01** is the published baseline. **Control** and **Final** are per-column medians of three alternating original/final pairs, including 300 timed micro steps after 40 warmups, 240 timed concurrent frames after 30 warmups and 20 seven-frame bursts per applicable case. These medians include both issues' changes. [02](02-pro-ai-zero-alloc.md) records the intermediate checkpoint. Individual final three-worker bursts reached 20.94 ms across the three trials.

Each micro row gives the mean observation, run and decode times, then total mean, p50, p95, p99 and maximum. All times are µs. The number beside a fighter is the item count.

| Policy · items | Build | Observe / run / decode | Total mean / p50 / p95 / p99 / max | Hash |
|---|---|---|---|---|
| Fox · 0 | 01 | 18.7 / 2504.5 / 1.5 | 2524.7 / 2483.7 / 3621.9 / 4170.2 / 6778.7 | `7a87bc24cc92a845` |
|  | Control | 13.7 / 1257.2 / 0.8 | 1271.6 / 1261.7 / 1349.4 / 1398.8 / 1449.4 |  |
|  | Final | 0.8 / 825.1 / 0.1 | 826.0 / 826.3 / 872.4 / 885.0 / 900.3 |  |
| Marth · 0 | 01 | 23.1 / 2719.0 / 1.5 | 2743.6 / 2629.5 / 4197.1 / 6399.9 / 7031.7 | `a38732eccabf3785` |
|  | Control | 17.1 / 1228.4 / 0.8 | 1246.7 / 1235.1 / 1321.3 / 1372.5 / 1447.3 |  |
|  | Final | 0.9 / 784.6 / 0.1 | 785.6 / 780.9 / 810.0 / 840.8 / 865.8 |  |
| Yoshi · 0 | 01 | 21.9 / 2584.4 / 1.3 | 2607.6 / 2518.3 / 3796.6 / 4502.3 / 5088.8 | `b7de4def4fd743a5` |
|  | Control | 17.2 / 1235.3 / 0.7 | 1253.1 / 1241.1 / 1320.5 / 1366.6 / 1405.9 |  |
|  | Final | 0.9 / 773.3 / 0.1 | 774.3 / 768.0 / 816.1 / 872.5 / 928.1 |  |
| Falco · 0 | 01 | 23.1 / 2611.1 / 1.5 | 2635.7 / 2557.7 / 4173.3 / 5913.9 / 6607.1 | `a37b4c9944ecf7e5` |
|  | Control | 17.0 / 1186.0 / 0.7 | 1203.2 / 1195.3 / 1279.5 / 1302.0 / 1334.3 |  |
|  | Final | 0.8 / 770.6 / 0.1 | 771.5 / 758.4 / 800.1 / 1024.2 / 1063.2 |  |
| Falco · 8 | 01 | 25.0 / 2583.8 / 1.4 | 2610.3 / 2553.6 / 3980.6 / 4976.0 / 6105.7 | `a37b4c9944ecf7e5` |
|  | Control | 17.7 / 1204.2 / 0.7 | 1222.7 / 1210.5 / 1299.0 / 1335.2 / 1371.4 |  |
|  | Final | 1.0 / 765.9 / 0.1 | 767.0 / 767.4 / 799.4 / 837.4 / 892.4 |  |
| Luigi · 8 | 01 | 19.6 / 2548.2 / 1.3 | 2569.2 / 2491.4 / 3660.2 / 6594.3 / 9076.8 | `8132f02d7288c685` |
|  | Control | 14.3 / 1210.9 / 0.8 | 1226.8 / 1195.7 / 1383.2 / 1563.2 / 1591.3 |  |
|  | Final | 0.8 / 749.0 / 0.1 | 750.0 / 748.7 / 770.5 / 791.5 / 822.6 |  |
| Sheik · 8 | 01 | 19.2 / 2490.5 / 1.4 | 2511.1 / 2501.2 / 3527.6 / 3917.0 / 7389.3 | `bd573442d7d43b43` |
|  | Control | 14.6 / 1206.5 / 0.8 | 1221.2 / 1209.7 / 1301.8 / 1380.3 / 1429.0 |  |
|  | Final | 0.9 / 749.4 / 0.1 | 750.3 / 750.1 / 767.4 / 801.6 / 829.0 |  |

The concurrent harness reports frame times in µs and seven-frame bursts in ms. Only single Fox reports a frame maximum. Issue 01 omitted that maximum. A blank hash cell repeats the one above.

| Workers | Build | Frame mean / p50 / p95 / p99 | Frame max | Burst mean / p95 / max | Hash |
|---|---|---|---|---|---|
| Fox | 01 | 2572.2 / 2472.6 / 4000.9 / 4610.2 | — | — | `4503ee33b98dca25` |
|  | Control | 1299.6 / 1263.3 / 1469.8 / 1672.9 | 1772.4 | — |  |
|  | Final | 796.0 / 785.7 / 841.7 / 902.6 | 961.1 | — |  |
| Fox + Falco | 01 | 3848.3 / 3865.9 / 5095.8 / 5822.9 | — | 26.53 / 28.00 / 28.46 | `bc4b8c3f66a84125` |
|  | Control | 1888.5 / 1884.3 / 1949.3 / 2002.5 | — | 13.01 / 13.49 / 14.13 |  |
|  | Final | 1552.4 / 1551.9 / 1651.2 / 1713.3 | — | 10.93 / 11.16 / 11.37 |  |
| Double Fox | 01 | 3233.3 / 3230.2 / 4615.9 / 5132.7 | — | 22.00 / 23.58 / 27.26 | `c82165ff6cd883e5` |
|  | Control | 1747.0 / 1744.2 / 1950.5 / 2095.7 | — | 12.04 / 13.11 / 13.23 |  |
|  | Final | 1144.4 / 1142.2 / 1188.0 / 1204.1 | — | 8.25 / 8.71 / 10.14 |  |
| Marth + Fox + Falco | 01 | 5600.0 / 5424.1 / 8332.7 / 10917.5 | — | 37.15 / 38.37 / 41.17 | `d3fc3d85a4e6e2c5` |
|  | Control | 2767.1 / 2750.3 / 2898.5 / 2957.9 | — | 19.41 / 20.42 / 21.10 |  |
|  | Final | 2460.4 / 2454.9 / 2527.2 / 2570.2 | — | 17.49 / 17.79 / 17.89 |  |
