# Local Markdown tracker

Commit the tracker with the project. Each effort lives under `.scratch/<effort>/`. Use one numbered file per ticket in `issues/NN-title.md`. Keep machine logs in ignored `.local/`.

## Planning

- Wayfinder uses `map.md` as an index. Decision tickets have a Question, a Type of `research`, `prototype`, `grilling` or `task`, and a Status of `open`, `claimed` or `resolved`. Add an Answer before resolving and link it from Decisions so far. A negative test can answer a question. It cannot establish a working integration.
- Use `spec.md` for a delivery effort. Each implementation ticket has a player outcome, acceptance checks and a [triage status](triage-labels.md). Each should demonstrate one behavior end to end.

## Working the queue

1. Run `python3 tools/next.py`. Take the first available ticket you can work. If a peer is unavailable, continue independent offline work.
2. Set `Status: claimed` before starting. Record discussion and evidence under Comments. If interrupted, return the ticket to its previous status with a note on what remains.
3. Set `Status: resolved` when the answer or checks are recorded. Include the ticket path in the commit body.

Use plain metadata lines under the title. `Blocked by: none` means immediately eligible. Otherwise list comma-separated IDs like `01, 02` or `platform/02` across efforts. Only resolved dependencies clear a ticket. Keep blocking edges accurate when decisions change.
