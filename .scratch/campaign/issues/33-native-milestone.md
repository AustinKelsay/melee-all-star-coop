# Play through a named duo on separate native clients

Status: resolved

Blocked by: 13, 30, 32

## Acceptance checks

The Windows rehearsal previously stopped before a milestone. Drive a seeded Themed Practice on isolated Linux and Windows clients via the ordinary invitation. Cross two portals, save then heal, verify both players receive the real boosted team, and compare confirmed replays, scores and fight signatures through the third fight. Keep production rules and working builds unchanged. Distinguish this from a physical Internet test.

## Comments

- Red checks caught swapped confirmations and an inconsistent guest history. `make -j4 test` passed, including 51 Python tests. The new checks distinguish a repeat visit from visits separated by combat. Also rechecked the previous split-vote session.
- The first rehearsal had a bad expectation imported from the menu fixture. The second fight in the walking route left both players alive. The verifier now follows the actual final combat frames into each room, through the agreed heal and into the next combat, and compares all recorded states and confirmed inputs.
- `COOP_CAPTURE=1 COOP_TEST_MILESTONE=1 tools/native/wine.sh native` passed on a4ce5adf5ddd1cf2ce07dc51. The isolated Linux host and Windows ZIP under Wine agreed on all five scenes, three fight codes and scores. Seed 33811 saved at 13% / 4%, then healed 37% / 8% to 0% / 8% with two Hearts left. Both clients defeated level 3 Balloon Club on Battlefield. 589 simulated drops, 1,173 rollbacks including 56 in Rest, up to seven frames. A second audit of both histories and replays passed. Only the Practice opener used 300% CPU starts. No physical Windows controller or Internet connection tested. Production build and invite unchanged.
