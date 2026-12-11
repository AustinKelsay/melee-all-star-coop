# Can isolated clients play both Encounters with Carryover?

Type: task

Status: resolved

Blocked by: none

## Question

Can two Linux clients on loopback use the existing Arena edit action or a private test integration to switch CPU pairs and start a new fight with agreed player damage? Check actual game state against the Run, including a mismatch case. Keep the two-computer check separate.

## Answer

Yes, locally. On 2026-12-11 two headless Linux clients using a [private v1.0.70 host](../../../docs/adr/0002-local-arena-probe.md) completed consecutive one-stock 2v2s in one Arena room. The menu's edit action switched 20XX CPU IDs 2 and 20 to 9 and 7. The host used the confirmed stock report to advance the same Run used in the offline rehearsal.

Ran `make -B test`, `make rehearse`, `tools/arena/build.sh`, then `tools/arena/test.sh <local-disc> <scenario>` for each [documented case](../../../docs/local-transition.md). Both clients agreed on match results, recorded player states and starting damage before control. Completed games reported zero desyncs.

- In the assisted opener, the human slots finished at about 5.73% and 8.19%. The host supplied whole percentages. The next fight began at 5% and 8% for Save, 0% and 8% for Heal A, and 5% and 0% for Heal B. The CPUs won fight two in all three cases. Both clients recorded defeat.
- The extra victory case put both CPU pairs at 300%. A survived fight two at 26% after B was knocked out. Both clients recorded victory. The other assisted cases gave this handicap only to the first CPU pair.
- A synthetic win at 37% and 81% produced those exact values, then 81% and 37% with reversed logical identities. A 1% disagreement cancelled the second setup on both clients before play. Removing the explicit refusal from a copy of the logs made the verifier reject the evidence.

All controls and confirmations were scripted. This verifies the transition and both endings on one machine. The [remote baseline](01-arena.md), real host reversal, interactive voting, retry and balance remain open.
