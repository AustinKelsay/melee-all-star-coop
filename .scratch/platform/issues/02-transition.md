# Which integration can start the second fight consistently?

Type: task

Status: open

Blocked by: 01

## Question

Which tested build can expose the confirmed result, map both humans across matches, and set the next opponents and starting damage identically on both peers?

Use a private throwaway build or a supported extension point. Try distinct starting values of 37% and 81%. Compare actual values before either player moves, reverse player order, then repeat. Check whether both clients can refuse a mismatched setup.

Record the revision, reproducible steps and smallest viable integration in an ADR. If the first candidate fails, add a follow-up task to this map and make it a blocker of this ticket. Resolve this ticket only when a working route is demonstrated.

## Comments

2026-12-11 — Start from the [local host experiment](03-local-transition.md) and [decision record](../../../docs/adr/0002-local-arena-probe.md). The local identity reversal uses scripted member IDs. Verify actual port and host order changes on two computers after the baseline passes.
