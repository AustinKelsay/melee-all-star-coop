# Keep trained rivals moving through network time corrections

Status: ready-for-agent
Blocked by: 05

## Acceptance checks

Measure a real clock correction. An ordinary catch-up in continuous combat must not erase the trained rival's pending controller decisions or stall for an answer never requested. Preserve stock time sync, input deadlines, ordinary clients and fresh warm-up across discontinuities and restarts. Add a failing regression and run the packaged guest under simulated latency. Verify actual policy continuity and agreement on inputs and post-frames.

## Comments

- The initial paired Plus run caught repeated policy resets even with matching inputs. See the [roster trial](08-more-fighters.md). The earlier base Windows test had the same symptom in the logs. Its packet-loss and state-agreement checks alone do not demonstrate good controller continuity.
