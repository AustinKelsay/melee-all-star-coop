# Keep trained rivals in control when their first appearance follows Sanctuary

Status: ready-for-agent
Blocked by: 15

## Acceptance checks

Identify why both trained rivals had only neutral pads in the Trial replay. Isolate model output, simulated input and recording before changing any behavior. Verify a branch from regular CPUs to a trained pair, then a mixed team. Keep the Solo teammate, ordinary CPUs, retries and human seats intact. Rebuild both targets after native changes. Recheck both clients' inputs and scores.

## Comments

- `COOP_TEST_PRO_FORK=trial python3 tools/arena_window.py solo` against `ea9d3a30a24e9923a3c66023` played seed 1092 with public settings. `play.sbpoRs` won on attempt four, replayed the agreed Trial, undid a heal and spent one Heart. Both clients recorded 0% and 100% going into fight two. The preview and both logs named Luigi and Sheik at 22 frames. The models loaded on the correct machines. The replay check failed for P3, then a direct check found only one neutral pad on both P3 and P4. P2 still produced 121 distinct inputs. The win cannot count as verification. The recorded fight starts in scene six.
