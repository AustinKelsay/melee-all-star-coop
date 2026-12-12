# Choose a stage pool for Classic

Status: resolved

Blocked by: 07

## Acceptance checks

Offer distinct, deterministic pools using supported stages. Preserve old seeds and move the host selection through invitations. Reject invalid settings. Keep the final destination.

## Comments

- The pinned doubles host permits Stadium, Yoshi's Story, Dream Land, Battlefield and Final Destination. Verified against `kDoublesStages` in `port/runtime/hle/yougame_lobby_wire.h` and the teams list in `slippi_stage_pool.h`. Fountain of Dreams is excluded in doubles.
- `STAGES=curated` preserves every original draw. `STAGES=competitive` shuffles all five without replacement per bag. `STAGES=home` prefers a stage for the first eligible opponent (Kirby, Yoshi or a Pokémon), then falls back to the original draw or a neutral stage. This is a limited home mix. The host lacks most of the full roster's home stages. All three avoid consecutive repeats and end on Final Destination.
- The host can send `length-difficulty-seed[-stages[-ai[-items]]]`. The host generates the seed once. Existing three-field invites keep Curated, Competitive AI and Items Off. Both parsers reject unknown choices. Preview any lineup offline with `build/rehearse --route 7-easy-33811-home-vanilla-curated` after `make build/rehearse`.
- `build/test-classic`, `build/test-run`, `build/test-challenges`, `sh tests/rehearse.sh` and `PYTHONPATH=tools:tests python3 -m unittest test_native` passed. Covered all lengths over 128 seeds per pool. Compared stage, opponents, level and goal against the pre-change implementation at 49c804e over 1,024 seeds, three lengths and four difficulties. All 184,320 default Encounters matched.
- A local matrix check passed all 27 settings combinations through `make -n native-classic`, host invitation encoding, guest decoding and the C++ route preview. Compiled the `tests/classic_room.cpp` fixture and ran `COOP_CLASSIC=25-hard-42-<pool>-competitive-off` for every pool. Both simulated seats produced identical setup logs across 26 attempts per pool, including a continue. These checks simulate combat and transport. Real remote play remains unverified.
