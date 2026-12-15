# Eliminate per-step allocations and hash lookups in Pro AI

Status: ready-for-agent
Blocked by: 01

## Acceptance checks

Refactor `phillip_ai.cpp` (persisted cleanly in `tools/arena/pro-ai.patch` and applied to `.local/upstream`) so steady-state `observe()`, `run()`'s recurrent-state `feedback` copy, `decode()`, and `Slot::answers` perform zero heap allocations and zero `std::unordered_map<std::string>` hash lookups per step:

- Pre-resolve all observation, feedback, and decode leaf descriptors at `load_policy()` time.
- Coalesce contiguous same-type feedback spans into direct `std::memcpy` transfers.
- Replace per-frame `std::set` / `std::map` item-slot tracking and `Slot::answers` map churn with fixed-capacity structures.
- Prove 100% bit-exact parity against the Issue 01 baseline fingerprints across all models, record before/after benchmark numbers, and pass `make test`.
