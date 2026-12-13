# Keep both Ice Climbers in the trained fighter's view

Status: resolved
Blocked by: 08

## Acceptance checks

A trained Solo partner that targets the Ice Climbers can see Nana on the same frame as Popo. A trained rival with an Adaptive delay sees both Climbers at the same delay. Never treat a follower as a separate opponent or a second score. Cover a target change, a missing follower, a retry and an ordinary fighter. Check a real encounter in an isolated profile.

## Comments

- Reading the replay path during Plus trials exposed two gaps. The Solo partner drops every follower event and the Adaptive view saves only the main fighter. All six checked policies have inputs for the opponent's Nana. Keep this fix separate from the roster change.

- A failing `tests/partner.cpp` fixture dropped Nana even when she arrived before Popo on the correct port. A second failure mixed the current follower flag with a delayed leader during a one-frame correction. The partner now reads both post-frame events into the same observation. The Adaptive history retains the entire opposing port. A missing follower produces no stale coordinates. The player's own side stays current.
- Checked that dispatching the follower only to the observation code is necessary. In a private test binary without the score guard, posting Nana's zero stocks incorrectly changed the Captain stock total and failed on both seats. `make -s test-pads test-classic-room` passed with the guard, including missing and reordered followers, a nearer rival, an airborne crossover, duplicate reads, retries, corrections and the paired room checks.
- Rebuilt Linux and Windows `bf4a074ac334559209845e11` from local caches. The Windows ZIP check, `make pro-ai-check` and isolated `make native-preflight` passed.

- `make solo ROUTE=first FIGHT=3 PARTNER=pro AI=adaptive+` with Ice Climbers picked on the grid. A private variant of the manual pad driver walked and used C-stick attacks through two real fights in a disposable display. Battlefield, P2 Pro Falco 18f, P3 Pro Luigi 22f and P4 Ice Climbers level 2 repeated, with 6,249 and 5,739 matching non-follower states, confirmed pads, no career, no desync and a clean exit. One loss then a win.
- Compared the two recordings' raw Nana events byte for byte on both teams. All 3,582 and 3,954 matched. Fed both attempts' post-frames to the real C++ partner observation code in a separate test. All 297 and 528 observations targeting Popo included his own follower at the recorded position. All 413 and 195 targeting Luigi excluded Nana, and the teammate's follower never became a target. The real fight check verifies the recorded inputs and the observation replay. The precise Adaptive history delay is covered in the unit test. No physical playtest or remote session.
