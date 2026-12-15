# Reuse ONNX Runtime tensors and tune multi-AI concurrency

Status: ready-for-agent
Blocked by: 02

## Acceptance checks

Eliminate per-step ONNX Runtime wrapper churn and unnecessary lock contention in `phillip_ai.cpp` (persisted cleanly in `tools/arena/pro-ai.patch`):

- Reuse persistent `OrtMemoryInfo*` and pre-bound input/output `OrtValue*` wrappers directly over `Buffers::in` / `Buffers::out` (eliminating per-step `CreateCpuMemoryInfo`, `CreateTensorWithDataAsOrtValue`, `ReleaseValue`, and redundant output `memcpy`).
- Avoid holding global `g_mutex` while waiting on a single slot's condition variable in `act()`.
- Benchmark ORT session options (`intra_op_num_threads`, spinning, memory pattern, shared-session vs per-slot contention under 2-AI and 3-AI workloads) and keep only changes that measurably improve p50/p95/p99 or multi-AI burst time.
- Prove 100% bit-exact parity against the Issue 01 baseline fingerprints across all models, record before/after benchmark numbers, and pass `make test`.
