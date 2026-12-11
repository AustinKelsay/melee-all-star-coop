# Working on Melee All-Star Co-op

Read [the brief](docs/game-brief.md), [the glossary](GLOSSARY.md) and [the campaign boundary](docs/adr/0001-campaign-boundary.md). Run `python3 tools/next.py` before choosing work.

Own engineering, architecture, tooling, ticket sequencing and reversible tuning. Bring the owner only consequential game design choices. Give one recommendation and explain what the players will feel. Never describe a provisional playtest rule as approved.

## Agent skills

### Issue tracker

Use tracked local Markdown under `.scratch/`. See [issue tracker](docs/agents/issue-tracker.md) for Wayfinder, specs and tickets.

### Triage labels

Use the five standard Pocock roles in [triage labels](docs/agents/triage-labels.md).

### Domain docs

Single context with a root glossary and short architecture decisions. See [domain docs](docs/agents/domain.md).

## Delivery

- Use Wayfinder for an uncertain route. For known behavior, use `to-spec` → `to-tickets` → test-driven implementation. The linked files also work without a skill runner.
- Claim one unblocked ticket. Write one failing behavioral test, make it pass, then repeat. Keep every change demonstrable through a public interface or a documented playtest.
- Keep one source of truth for each rule. Use the same campaign logic in the offline rehearsal and the game. Never advance a Run from a predicted frame.
- Record the command, result and limits of verification on the ticket. Distinguish offline tests, two local clients and two remote players. Re-run `python3 tools/next.py` and `git diff --check` before handoff.
- Keep private tests isolated from normal Slippi and UnclePunch profiles and public matchmaking. On plebdev-ultra, follow the parent Slippi setup instructions before machine work. Put machine findings in the setup repo and sanitized campaign findings here. Leave network configuration to the owner.
