---
status: accepted
---

# Use original stage objects in the playable Sanctuary

This extends the stock-library decisions in [the Arena probe](0002-local-arena-probe.md) and [native campaign](0003-native-campaign.md). The release API has no reversible item operation. Build a separate library from the pinned game sources and native adaptations. Register a small callback table when loading it. Limit the new stage behavior to a walking campaign visit.

The stage creates an actual Heart Container item for each eligible destination when the team has Hearts. An AI partner is eligible. The two containers are destinations for the shared supply. Ordinary grabs, falling and expiration are disabled. The item stays in its stationary state and the draw callback follows the campaign vote, including the flight, disappearance and undo. Item teardown cannot change the original All-Star inventory. The confirmed portal still commits damage and cost once. This preserves [the campaign boundary](0001-campaign-boundary.md).

Attach defeated fighters to the original stage joints using the game's trophy routine. Fill the front row first and use only cleared encounters. The stage has one model for Zelda and Sheik. The menu can still distinguish them.

The two platforms compile the same change. Each library travels with its own snapshot exclusions. The room version distinguishes native and stock simulations. The single-machine escape hatch and older stock builds keep the previous presentation. See [build and rollback](../native.md#build-native-sanctuary-objects).
