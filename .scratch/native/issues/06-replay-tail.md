# Keep retry recordings consistent through the final rollback

Status: needs-triage

Blocked by: 05

## Player outcome

Both players can compare the same fight code when a retry ends during a rollback.

## Acceptance checks

- Reproduce a late pending remote input at the last KO. Check replay bookends, final inputs, post-frame fighter states and the confirmed result independently.
- Preserve strict comparison of every recorded fighter state. Verify that a changed confirmed frame still fails the check.
- Re-run the two-client practice test with a Linux host and a packaged Windows guest under simulated latency and loss.

## Comments

The first two fights of a Linux and Wine practice Run matched. On retry one recording marked frames 205–211 pending and the last five post-frame states of P2 differed on frames 207–211. Both clients confirmed the same score and result and reported zero in-game desyncs. This is insufficient to conclude why the recordings differ.
