# Face trained opponents on a seeded route

Status: resolved
Blocked by: 02

## Acceptance checks

Add an opt-in launch rule, show actual pilots on the route, play a trained pair and mixed CPU matches. Verify encounter identities, stock credit, Sanctuary and retry. Keep training away from menu and room inputs.

## Comments

- `make route-preview ROUTE=first AI=pro` shows two trained rivals on fight 1, an ordinary pair on fight 2, mixed teams on 6 and 7. The original seed, stages and goals match. Pro has a separate Classic best. Local settings only offer the style when the cache checks out.
- `make -j3 test test-classic-room test-classic-presets test-journey-presets` passed, including 133 Python checks, both sides of each invitation, 15,552 configurations per campaign, a Boss Duo retry and multi-stock Captains. Hardware and transport are simulated in the room tests.
- `COOP_TEST_PRO=1 python3 tools/arena_window.py fight-couch` and `fight-solo` with the private disc, virtual inputs and disposable displays passed. Both real attempts against Fox + Falco and Peach + Marth agreed on all confirmed pads and post-frame states. No credit. Rechecked the new pad validator on both pairs of recordings. `COOP_TEST_CLASSIC=1 COOP_TEST_PRO=1 SANCTUARY=walk AI=pro python3 tools/arena_window.py practice` also passed the scripted high-damage opener, Heart proposal, undo, agreement, portal and ordinary CPU match. Derive Pro carryover from the finished replay, since models sample different inputs every game.
- The first packaged Wine exercise caught a P4 input mismatch at replay frame 21 on the oldest frame of a seven-frame rollback. A model owner's current pad also occupies one entry. The new boundary test reserves that entry. Other games keep their original rollback window.

- `COOP_TEST_PRO=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk COOP_VIRTUAL=1 tools/native/wine.sh native` passed on build `db12902a458806271139fb01` after the fix. Freshly packaged guest under Wine, Linux host, isolated packet-loss simulation only. Across the trained opener, playable Sanctuary and ordinary second fight, 590 dropped packets, median 81–82 ms, 800 rollbacks up to six frames, zero desyncs. The 2,935 post-frame samples and confirmed input records in the opener matched. P2 carried 12% through a P1 Heart vote. Keyboard and scripted controls on one machine, no physical controller, native Windows or internet claim.
