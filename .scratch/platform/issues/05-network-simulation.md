# Can the two players finish a Run with latency, jitter and packet loss?

Type: task

Status: resolved

Blocked by: 04

## Question

Exercise two independent scripted players on an isolated link. Verify actual packet delay and loss, both host orders, votes, game results and replay agreement. Keep remote pairing as a separate test.

## Answer

Yes, on the simulated link. On 2026-12-11 two headless Linux clients running the private v1.0.70 test host finished two fights in each of four isolated rooms. Both clients agreed on fighter states, recorded controls, CPU changes, split votes, healing and outcomes. All eight games reported zero desyncs. Both profiles produced the same results for a given host order.

Ran `tools/arena/test.sh <local-disc> <scenario> <profile>` with [normal game pacing and netem](../../../docs/local-transition.md#simulated-network). Rechecked all four sessions with `python3 tools/arena_replay.py <run-directory> <scenario> <profile>`. Two outer test commands ended before their clients finished. The clients completed inside their namespaces and the independent checks passed against their final logs, replays and queue counters.

| Profile | Scenario | Match median ping | Session drops | Deepest rollback | Fight two in port order | Ending |
| --- | --- | --- | --- | --- | --- | --- |
| regional | duo | 42–43 ms | 49 | 1 frame | 0% and 8% | Defeat |
| regional | swap | 42–43 ms | 125 | 1 frame | 5% and 0% | Victory |
| rough | duo | 80–81 ms | 98 | 2 frames | 0% and 8% | Defeat |
| rough | swap | 80 ms | 245 | 3 frames | 5% and 0% | Victory |

The ping range covers both clients' per-match medians. Drops include menus and room messages. The runs included rollbacks and stalls. Higher latency had more corrections. This test cannot establish how responsive the controls feel.

The plain `duo` regression and `make -B test` passed. The checker rejected missing or incorrect network profiles, missing drops, incorrect ping and retained capabilities.

The players used separate scripts and the first opponents started at 300%. Each simulated link used a fixed seed and one machine. The [two-computer check](01-arena.md) remains open for actual pairing, live controller use and playability.
