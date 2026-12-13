# Do long periods of standing still indicate a lost controller?

Status: ready-for-agent
Blocked by: 12

## Question

A live unassisted rehearsal with two trained rivals produced 204 consecutive Wait frames with one neutral pad on P3. Investigate whether the model produced each input or whether the bridge ever goes silent. Check time corrections and target switches. Fix a reproducible integration problem and verify both platforms if found. Do not override the model's choices or tune the difficulty from this sample.

## Comments

- Adaptive Hard, seed 33811. The Linux FOX controller has two starts, at frames 0 and 633, with the queued inputs retained at 633. Wait was frames 284–487. The Windows FALCO controller's longest Wait was 21 frames. Both input streams and the fight receipts matched.
