# Earn shared Hearts for attacking together

Status: resolved

Blocked by: 44

## Acceptance checks

Choose Doubles locally or through a private invitation. Preserve existing seeds, offer slots and defaults. Offer a timed pair of enemy eliminations, one KO per teammate, credited damage from both, or two credited enemy KOs. Display a live readout and the settled result. Exclude starting damage, CPU hits on each other and unconfirmed results from player credit. Verify corrections, knockouts, continues, reversed seats, split votes, and mismatched evidence. Play Solo, shared screen and packaged rollback in isolation.

## Comments

- Added the opt-in Doubles deck in local settings and invitations. The ten-second window is a tuning choice. Existing option indices, random draws, bonus slots and ordinary result packets stay unchanged. For a Doubles offer, the two peers also compare hitter mask, KOs by player, enemy outs and exact frame gap before settlement. A wipe leaves the goal open. Missing stock evidence cannot grant a bonus.
- New tests failed first on the missing credit model, missing live pending state, the paired payout without enemy frames and the missing replay receipt check. `make -j4 test test-pads test-classic-room test-classic-presets` passed. Checks include corrected samples, seat reversal, CPU hits, 600 vs 601 frames, two paired rooms, one frame of disagreement with identical rewards, 5,184 presets and 384 seeded route comparisons. All 144 saved preview comparisons matched. The final Python run passed 59 tests.
- `SANCTUARY=walk COOP_TEST_DOUBLES=1 python3 tools/arena_window.py setup` selected Doubles with a level 8 partner, played through the P1 knockout and One-Two reward, then healed P1 and opened fight two at 0% / 82% with three Hearts. The first packaged `COOP_TEST_CLASSIC=1 COOP_TEST_DOUBLES=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` pass on d2f0be6eeae4a29fef914fd8 saw 321 rollbacks, 61 in Rest. A split kept all four Hearts. The follow-up HUD uses gold while a hit or KO is pending.
- `python3 tools/arena_window.py doubles` with capture on 820e681b70704c6c1f507632 cleared Standard on the first finale retry. Both shared-screen Practice recordings matched through 14 battles and 12 portal visits. One-Two, Split KOs and Full Credit earned Hearts. Tag Team missed with no damage from P2. `python3 tools/full_classic.py PATH` independently verified this Run and the older Teamwork Run (2/4), including their distinct carryovers.
- On that matching Linux and Windows build, `COOP_TEST_CLASSIC=1 COOP_TEST_DOUBLES=split SANCTUARY=walk tools/native/wine.sh native` missed Split KOs, kept three Hearts, then spent one and started at 0% / 8%. The isolated simulated link dropped 199 packets and rolled back 335 times, 34 in Rest. `tools/arena/challenges.sh .local/disc.iso doubles` passed all four headless openers and the receipts matched all eight replays. Both builds passed native preflight and ZIP verification. All play was scripted on one machine with disposable profiles and displays. Windows ran under Wine. Two physical players, real adapters and the internet remain untested.
