# Earn a shared Heart in the playable Sanctuary

Status: resolved
Blocked by: none

## Acceptance checks

With fight goals enabled, offer five seeded targets after fight 3 of 7, fights 4 and 9 of 13, or fights 4, 10, 16 and 22 of 25 in every campaign. Touch all five in 900 confirmed frames from the first hit to earn one immediately usable Heart. Both humans count. Skipping or timing out costs nothing. Preserve the exit, healing votes, Solo partner controls and menu Rest. Verify rollback replacement, the deadline, re-entry, sound and agreement between simulated peers.

## Comments

### December 14, 2026

The playable room rotates four courses from the seed and the milestone index. Its confirmed replay sink uses logical player IDs and positions independently of Heart availability and button input. The existing paired result gate compares the resulting Heart supply. A split ballot keeps the Heart without offering a second payout. Fight-goal totals stay independent.

**Reachability.** Read the installed stage 85 collision segments and map markers in memory, using the 1.1 ground scale. The floor extends from x = −198 to 198. Camera markers are (−132, 93.5) and (132, −17.6). Blast markers are (−215.875, 189.475) and (223.3, −111.1). Spawn is (−66, 11) and the exit is (22, 11). The floor beneath the courses is between y = 0 and 1.58. A radius of 13 from body height 8 puts the highest contact at a minimum foot height of 15. A conservative full jump estimate from the installed fighter attributes, summing positive upward velocity after each gravity step, gave a roster minimum of 19.2. Ganondorf, Bowser and Link each exceeded 24. This is a geometry check. Live movement and camera framing still need playtesting.

**Verification.** The new checks first failed on missing Target Rush behavior, a touching pair of target circles, missing room activation and missing audio cues. The following checks passed after implementation.

- `make test` covered all four layouts, campaign schedules, goals off, ordering, Solo, skipping, frame 899 vs 900, zero balance, saving, same-room healing, restart and split votes. The default Python interpreter skipped three of 205 tests.
- `make test-pads` passed 32 checks. `make test-classic-room` passed 41 cases including two simulated seats with different predictions, a replacement follower, identical confirmed hit frames, a Heart and an agreed exit.
- `PYTHONPATH=tools .local/remote-env/bin/python -m unittest discover -s tests` passed all 205 tests.
- `g++ -std=c++17 -fsyntax-only` passed for draw.cpp, probe.cpp and play.cpp with the pinned Linux headers, SDL2 and ImGui. The Target Rush unit test passed with AddressSanitizer and UndefinedBehaviorSanitizer.
- An isolated ImGui harness generated 48 headless draws across all courses, six states and 4:3 and 16:9, checking banner bounds and disappearance. Synth tests covered stereo float and signed 16-bit output, rising pitch, silence and mute.
- No native rebuild, game launch, physical controller, speaker or remote playtest. Check the field and chimes on the new matched builds before release.
