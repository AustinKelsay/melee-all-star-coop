# Show each rival’s stocks and the best finale attempt

Status: resolved

Blocked by: 57

## Acceptance checks

In Encore and Boss Duo show named rival stock counts, including swapped slots, corrections, one eliminated rival and a retry. Show the last and best confirmed effort on a defeat and in the recap. Preserve Elite, seeds, roster, votes and reward eligibility. Verify with actual game recordings at two aspect ratios.

## Comments

- Began with a failing stock preview test. The live indicator reads replaceable post-frame samples in lineup order. The attempt tally reads final rival stocks from the existing ReportGame fields, only after the same result gate as the score. No change to rule strings, invitations or combat. Elite gets no panel.
- `make -j4 test test-pads test-classic-room test-classic-presets` and the expanded paired room test passed. Exercised reversed CPU slots, stale samples, corrections, an eliminated player, a failed attempt after a better one, suppression before confirmation, and a fresh Run. Preflight and portable checks agreed on c626666ff4c6ab82a18bdbd0. The previous 144 route previews matched.
- `COOP_CAPTURE=1 python3 tools/arena_window.py encore` passed both local attempts at normal starting damage, including the preview and results in 16:9 and 4:3. Checked both replays with verify_finales. Each attempt took 0 of 3 enemy stocks.
- `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py boss` with a private recording wrapper passed 14 scenes. Both recordings showed two stocks taken on try one, then three on try two. The team lost both fights. A synthetic wrong best on seat two was rejected. The Hard Practice clip in `dist/Playable-Sanctuary/Team-Stats/Last-Stock.mp4` is silent, cut with holds on results and decoded end-to-end. Enemy starts assisted at 300%. No physical controllers or remote players.
