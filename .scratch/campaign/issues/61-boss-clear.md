# Check a Boss Duo victory against both recordings

Status: ready-for-agent

Blocked by: 60

## Acceptance checks

Drive an assisted Short Easy Run through all six portals and a real Boss Duo victory. Match the ending and rival stock history on both seats. Check the recap at both widths, keep career credit off and distinguish this case from the existing Hard replay. Keep automated retries bounded. Verify that starting over after a clear requires both players and restores starting Hearts on the new seed.

## Comments

- **Open for a real victory.** The current scripted controllers reached the finale twice and never won it. Do not repeat the same long run expecting different evidence. Keep the game rules intact. Try a different virtual input script in isolated Practice or a seeded matchup with a different pair. A short test using the existing finale rehearsal can screen a script before doing all six visits. No need to change Easy continues or weaken the verification.
- Added a Short Easy Boss Duo test with Vanilla AI. First reproduced the Hard replay misclassification. The verifier now distinguishes levels on the same route. A changed guest report on a private copy previously passed the full-run offline check. Now it fails at the altered best. Original Hard Boss Duo and Encore recordings passed, including pre-report recordings that explicitly say they lack rival reports. Verification also rejects a surviving team with any rival stock left.
- The first private playthrough used Progressive AI. The scripted team lost six times to the last pair and took at most two stocks. During fight four another thread inserted three diagnostic lines into a score. `verify_scores` failed on seat 0 at game 7. Replaced the four writes with one call that logs both seats together. No scoring, difficulty, invitation or career rule changed.
- On matched build `c579092c1d1ef24b1f3feb18`, `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py boss-easy` with a private window recorder reached both goals and all six portals. The test hit its five-retry limit and correctly failed the clear requirement. Every rival began each fight at 300% in this assisted local test. The team took 2, 1, 3, 3, 1 and 1 of the four stocks. The Continue screen kept a best of three. No Practice career. Screens and the decoded 47.5s silent cut are in the ignored `dist/Playable-Sanctuary/Team-Stats` folder.
- `python3 tools/full_classic.py --stopped .local/arena/play.D8MwZH` independently verified both sets of 18 scenes, scores and reported bests as a stopped loss. Without the switch it rejected the unfinished Run. The alternate width victory recap and New Run confirmation checks remain unproven live. The fresh-start verifier has synthetic coverage for a stale seed, Hearts, scene and duplicate restart. Do not claim a win or a verified New Run.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed, 72 Python tests and 7,776 presets. Preflight, Windows ZIP match, all 144 prior previews and the earlier paired 16-scene replay passed. `COOP_CAPTURE=1 COOP_TEST_STATS=1 COOP_TEST_BOSS=1 COOP_TEST_DOUBLES=1 COOP_TEST_WALK_SPLIT=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk tools/native/wine.sh native` passed on the updated build. Four scenes, 331 rollbacks including 60 in Rest, 80–82 ms medians. A split kept four Hearts and a joint P1 heal left three with 0% / 8%. Simulated Linux host and packaged guest under Wine, no remote player or physical Windows.
