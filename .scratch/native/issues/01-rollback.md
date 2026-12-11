# Let each playable client predict combat and agree on the finish

Status: resolved

Blocked by: none

## Acceptance checks

- In separate windows the engine can roll back late inputs. The couch and stream retain their existing behavior.
- Exchange confirmed encounter reports over the reliable room link before advancing either Run. Reject inconsistent outcomes or repeated reports.
- Verify real rollbacks, split vote, heal and retry in the playable campaign with network impairment.

## Comments

- `make test` passed. The original two-window run failed the new rollback check with zero corrections.
- `python3 tools/arena_window.py pair-practice --link rough` passed on two local windows with 131 dropped packets, 83–85 ms medians and 250 corrections up to seven frames. Both confirmed all three encounters through the split vote, heal and retry. Replays agree on every fighter state and confirmed input. One earlier run showed the recorder can close with a speculative stick value in its last frame, so only explicitly pending inputs in the rollback window are exempt.
- Still one computer, scripted combat and a shared loopback network.
