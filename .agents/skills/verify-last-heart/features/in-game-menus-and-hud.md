# In-Game Menus & HUD

All in-game C++ overlays — the native Doubles roster Info/Rules screen, Sanctuary HUD, Adventure fork cards, Roguelike shops & Star Forge, VS cards, Results, Recap, and Trophy Room — render cleanly without clipping or overlap across six resolutions and respond cleanly to controllers.

## Sub-features

- `hud.solo` — Check the single-fighter grid, 1v1, 1v2 and 1v3 previews, P1-only Sanctuary, solo challenges and 1P Results Run Card. No P2, teammate votes or Co-MVPs should appear.
- `hud.roster_info`: Native Doubles roster banner, seat prompts, and one-rule-at-a-time Info/Rules overlay with clear descriptions.
- `hud.sanctuary`: Carry damage, Hearts, route preview, goal details, and portal exit indicator.
- `hud.campaigns`: Adventure fork choices (Spring, Cache, Shrine, Refuge, Trial, Captain, Gauntlet, Summit) and Roguelike shops, Armory, Star Forge, Relic Forge and Cursed Altars. Check 24 doubles upgrades including Momentum Band, Iron Anchor, Scavenger Pack and Phoenix Feather. The four Cursed Relics are Blood Oath, Fragile Crown, Greed Pact and Soul Tax.
- `hud.results`: Results Run Card with Team Stats, build counts and synergies, teamwork awards, nine medals including Boss Slayer, Fighter Clear Wall, and shared continue/reselect prompts.

## How to get to it (user POV)

- Press `Y` (or move the Melee glove to Info/Rules) on the roster screen, walk through the Sanctuary between fights, or hold `Z` for Trophy Room / Fight Recap.

## Driving it with Headless C++ Renderer (`make test-hud`)

Preconditions: C++17 compiler available (`g++`).

- **Multi-resolution HUD sweep:** Run `make test-hud` (executes `build/test-hud`). Expect `PASS <N> headless overlay frames across six resolutions` and exit 0 with zero clipping/overflow assertions.
- **Controller & screen state machine tests:** Run `make test` (exercises `test-roster-prompt`, `test-rules`, `test-setup`, `test-results`, `test-recap`, `test-adventure`, `test-roguelike`, `test-desktop`). Expect exit 0.

- **Build checks** — Run `./build/test-roguelike`, `./build/test-rules` and `PYTHONPATH=tools .local/remote-env/bin/python -m unittest tests.test_records`. For True Solo verify 21 upgrades, Fighting Spirit in place of Team Spirit and no Shared Heart, Rescue Bell or Phoenix Feather. With goals on, check all nine synergies against [the upgrade table](../../../../docs/play.md#branching-campaigns), including Unbreakable, Crimson Pact, High Roller and Overdrive. Use the Career flow to verify the shareable version of the Results card.

## Gotchas

- Any change to copy length in `tools/arena/*_text.hpp` or panel layout in `tools/arena/{rules,select,rest_hud,gallery,results}.hpp` can clip at 640×480 or 4:3 resolutions — always re-run `make test-hud` after copy edits.
