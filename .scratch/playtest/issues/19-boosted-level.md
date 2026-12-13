# Lead with the actual level of both rivals

Status: resolved
Blocked by: 18

## Acceptance checks

A Trial advertised at CPU LV 2 should still read CPU LV 2 when the team reaches the room. Explain the boost after the applied level. Keep boosts for named teams, the level 9 cap and all unboosted levels clear. Check compact and wide layouts, real stage and CPU slot values, and the same UI in the packaged Windows guest. No balance, seed or invitation changes beyond the required matching build stamp.

## Comments

On the couch Adventure recording play.2lXmEK, the fork offered CPU LV 2. After agreement, Sanctuary said CPU LV 1 to 2, which also reads like a range across the two opponents. The plan chose 2 for both. Classic's Themed guide needs a sentence explaining that label. Use the same wording for the applied boost in all campaigns.

- `ulimit -c 0; make -s build/test-lineup && ./build/test-lineup` failed on the Adventure fork with the old text. It now passes for both branching campaigns, the ordinary level, named teams, raised level 9 and an unboosted finale at the cap. All three modes use the same preview. Only the label and its width changed in the game.
- `JOBS=5 tools/arena/build.sh`, `UV_OFFLINE=1 make native-preflight`, `UV_OFFLINE=1 JOBS=4 make native-portable` and `make -j3 test test-pads test-classic-room test-desktop-pads test-journey-presets test-classic-presets` passed. Matching build `c107df8fa7b44b9a45c10ae7`. Windows ZIP SHA-256 `fae773ed8c74e8cf4260b8c4167de6b02b175c0b43b35716ff9f745668304d08`.
- Isolated checks used `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 SANCTUARY=walk COOP_TEST_MENU_RELEASE=1`. With `COOP_TEST_JOURNEY=adventure COOP_TEST_ELITE=1 COOP_TEST_AUDIO=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py boss-easy` (play.uptJkQ), seven accelerated fights, six portals, four goals and a new seed passed. Checked the compact and wide rooms. The selected Trial read LV 2 (was 1), then the named team read LV 3 (was 2). Both sets of local replays had levels 2/2 on stage 3 and 3/3 on stage 31.
- Ran `COOP_TEST_CLASSIC=1 COOP_TEST_JOURNEY=adventure tools/native/wine.sh native`, then `COOP_TEST_JOURNEY=roguelike` with the same settings, each using a fresh extraction of the ZIP on a simulated regional link. The Windows room is now captured separately. Verified three scenes per peer, including a split vote and agreement, and read the actual CPU slots in both replays. Adventure (native.nq7aypkm) showed LV 2 (was 1) in the guest and played at 2/2. Roguelike (native.vchct95d) showed the regular LV 1 and played at 1/1 after a split shop vote and a five-coin purchase. Both took 13/0 to 0/0 with two Hearts left. The guest checks logged 646 and 850 rollbacks, 28 and 30 in Sanctuary. Only the opening opponents started at 300%. Scripted input, Wine and local simulation cannot verify real hardware or internet play.
