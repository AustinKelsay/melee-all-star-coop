# Verify engine options for AI and items

Status: resolved

Blocked by: 07

## Acceptance checks

Investigate the pinned host and expose supported AI and item rules with tests. Preserve existing defaults. Document any limitations and keep unsupported options out of play.

## Comments

- The pinned online engine enables 20XX for the whole match from the Pro AI seat reply. Vanilla clears that flag. Competitive keeps 20XX throughout, as before. Progressive starts with Vanilla and enables 20XX at fights 4, 7 or 13 of a 7, 13 or 25 fight Run. This timing is provisional. It includes a solo CPU partner. Difficulty still controls CPU levels separately. No external models are needed.
- Apply the Item Switch after the lobby writes its defaults. Off keeps the original bytes. Classic uses Medium with every item enabled. Curated uses Low with Mr. Saturn, Parasol, Green Shell, Freezie, Flipper and Bunny Hood, keeping the four native container bits. The [pinned Item Switch](https://github.com/doldecomp/melee/blob/039c4bf4ca33338c35d21901ad19b7ede19d19ad/src/melee/gm/gm_1601.c#L2061-L2075) uses the [native item kind numbers](https://github.com/doldecomp/melee/blob/039c4bf4ca33338c35d21901ad19b7ede19d19ad/src/melee/it/forward.h#L106-L143).
- The game hashes the resulting match block, including item rules, before play. The private host also folds the effective AI switch into the same agreement because the game requests it separately. Bot picks created before the opening menu finishes are refreshed if needed.
- `g++ -std=c++17 -Wall -Wextra -Wpedantic -Itools/arena -Isrc tests/rules.cpp src/run.cpp -o build/test-rules && ./build/test-rules` passed. Verified unchanged defaults, the exact byte ranges and both masks, fixed AI choices, all Progressive transitions, retries and restarts. The host patch applied cleanly in a dry run against the two pinned source files.
- Ran `COOP_CLASSIC=<settings> tools/arena/test.sh .local/disc.iso classic` on two isolated Linux clients with `7-easy-33811-curated-vanilla-classic`, `13-normal-7-competitive-progressive-curated`, `13-easy-25-home-competitive-off` and legacy `13-normal-7`. All four passed. Both seats agreed on post-frame states. Checked the Item Switch bytes in each Slippi Game Start and the CPU controller requested by the game. The verifier rejected deliberately incorrect item and AI expectations.
- For a longer item test, used a temporary copy of the same fixture with both scripted players idle through frame 2399. Seed 33811 on 7 Easy and Vanilla AI gave a capsule at frame 859 with Curated. Classic produced item kinds 34, 19 and 24 on frames 459, 1094 and 1663. Both replays agreed on the first frame of each item kind. This samples item drops and does not cover every item.
- Checked the actual Progressive switch with a temporary copy of the headless fixture using `7-easy-33811-curated-progressive-off`, both `COOP_VOTES=012` and a 21,000-frame cap. The scripted team saved, healed P1 and healed P2. Both games requested Vanilla for fights 1–3 and enabled 20XX on fight 4. All four games completed with zero desyncs and 15,706 matching post-frame records across the four fights. The team lost fight 4.
- Headless checks use scripted player inputs and 300% opponent damage in the opening fight. Subsequent opponents start at 0%. These results cover local clients only, with no full human Run or remote test.
- `COOP_TEST_CLASSIC=1 COOP_TEST_RULES=1 tools/native/wine.sh native-live` passed on build 9983e02de915259037291eec. The real packaged Windows guest under Wine joined a Linux host in Home mix with Progressive AI and Curated items. The two seats moved independently for 29 and 27 frames. Match medians were 80–82 ms, with 120 simulated drops and 28 rollbacks up to seven frames deep. Both finalized replays, scores and results agreed. This was one computer.
