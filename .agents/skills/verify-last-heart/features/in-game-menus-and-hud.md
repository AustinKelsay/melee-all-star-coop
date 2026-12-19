# In-Game Menus & HUD

All in-game C++ overlays — the native Doubles roster Info/Rules screen, Sanctuary HUD, Adventure fork cards, Roguelike shops & Star Forge, VS cards, Results, Recap, and Trophy Room — render cleanly without clipping or overlap across six resolutions and respond cleanly to controllers.

## Sub-features

- `hud.roster_info`: Native Doubles roster banner, seat prompts, and one-rule-at-a-time Info/Rules overlay with clear descriptions.
- `hud.sanctuary`: Carry damage, Hearts, route preview, goal details, and portal exit indicator.
- `hud.campaigns`: Adventure fork choices (Spring, Cache, Shrine, Refuge, Trial, Captain, Gauntlet, Summit) and Roguelike shop/Armory/Star Forge descriptions.
- `hud.results`: Post-run awards, medals, Fighter Clear Wall, and shared continue/reselect prompts.

## How to get to it (user POV)

- Press `Y` (or move the Melee glove to Info/Rules) on the roster screen, walk through the Sanctuary between fights, or hold `Z` for Trophy Room / Fight Recap.

## Driving it with Headless C++ Renderer (`make test-hud`)

Preconditions: C++17 compiler available (`g++`).

- **Multi-resolution HUD sweep:** Run `make test-hud` (executes `build/test-hud`). Expect `PASS <N> headless overlay frames across six resolutions` and exit 0 with zero clipping/overflow assertions.
- **Controller & screen state machine tests:** Run `make test` (exercises `test-roster-prompt`, `test-rules`, `test-setup`, `test-results`, `test-recap`, `test-adventure`, `test-roguelike`, `test-desktop`). Expect exit 0.

## Gotchas

- Any change to copy length in `tools/arena/*_text.hpp` or panel layout in `tools/arena/{rules,select,rest_hud,gallery,results}.hpp` can clip at 640×480 or 4:3 resolutions — always re-run `make test-hud` after copy edits.
