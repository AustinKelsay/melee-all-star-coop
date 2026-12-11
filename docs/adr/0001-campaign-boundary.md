---
status: accepted
---

# Keep Run progression outside the rollback simulation

Both peers apply the same confirmed Encounter result and agreed Rest choice to the same Run state. The campaign produces the next Encounter or an ending. The game owns inputs, combat, rollback and the final result.

A predicted knockout can disappear during rollback. Committing progression on that frame could spend a Heart twice or put the peers in different fights. Accept each transition once per Run and Encounter, preserve player identity across port changes, and stop before starting a fight if the peers disagree.

This costs a synchronization step between fights. It also lets a scripted test exercise the real campaign without a game image. The choice of game engine remains open.
