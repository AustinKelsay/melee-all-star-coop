# Can Solo use the installed character select and pass its pick to Classic?

Type: prototype
Status: resolved
Blocked by: 72

## Question

Can the player use the game's own cursor and coin, cancel a pick and press Start to enter a private Classic fight without searching or entering a code? Preserve the working grid, CPU partner, route, settings and rollback boundary. Check actual game input, sound and both recordings before proposing a default.

## Comments


- The installed host exposes two different screens. Classic reaches the single-player Direct roster in scene 08/00. Its Arena pick report distinguishes a hover from a placed coin. Doubles uses the Friends lobby protocol and normally starts a search. The [second seat](76-native-team.md) needs a separate integration.
- `make test-pads` first failed on missing stick and A input to the game. The new profile test also failed before the launcher could omit the scripted coin. The visible Solo seat now stops automated input at the start of character select. The hidden CPU seat keeps its existing script. Start stays in Classic. The game draws the roster and player card and supplies the selection effects. The host substitutes Classic details for the Direct code prompt and hides Arena controls.
- Initial isolated Linux probes (.local/arena/play.TpYVBI and play.f8ZzZm) changed fighter 22 to 8 with B, then reached the first fight with CPU 20. Checked the panel at 1152×648 and 864×648. The first audio dump contained an effect on entry. Added a failing mute check and gated menu effects until movement or a coin input.
- Saved the previous pair in .local/fallback-9063242 and dist/Last-Heart-Windows-9063242.zip. `tools/arena/build.sh`, `UV_OFFLINE=1 make native-portable` and `UV_OFFLINE=1 make native-preflight` passed for 77e8794e224f66ee3720edb0. No game library or game data changes.
- `make -j3 test test-pads test-classic-room test-classic-presets` passed, including 83 Python tests, 7,776 presets, simulated port 4, held Start before a pick, native undo, closing settings and the original paired room tests.
- In an isolated `make solo SELECT=native LENGTH=7 DIFFICULTY=easy SEED=33811` test, opened the map and gallery, released them and held B with the coin up. The native scene exited. The launcher reopened a fresh room on the grid and reached frame 120 of the fight (.local/arena/play.euHAfK and play.kmFBRh). Repeated with play.3Mdr6f and play.C3alfS after forwarding the resolved seed on Back.
- `COOP_TEST_CLASSIC=1 COOP_TEST_SELECT=1 tools/native/wine.sh native-live` passed with the extracted Windows kit and Linux build (.local/arena/native.eh0hmkk4). Both recordings agreed on the grid picks and green team. The isolated link had 87 simulated drops and 22 rollbacks up to seven frames. No reported desyncs. This is a regression check for the existing two-player path.
- `COOP_CAPTURE=1 python3 tools/arena_window.py game-select` passed on Linux (.local/arena/play.TfXZuW). The game effects channel stayed silent before input. Start with no pick stayed in the room. The game reported 22, unpicked, then 8. Changed partner to 19 and team to blue. Both seats completed the featured Boss Duo fight twice with the chosen fighter, level 7 CPU partner, stage 32, two stocks per rival, movement and no career credit. Rechecked all four recordings after adding an explicit partner level check.

## Answer

Yes for Linux Solo. Use `make solo ROUTE=first SELECT=native`. Classic still supplies the panel, settings and Start behavior. The portrait shows the regular outfit while the panel names the actual team color. The one-player screen has no second controller slot. Keep the grid as default pending physical testing and the two-seat work. Tests used isolated virtual displays, scripted keyboard inputs, simulated pads, captured audio and Wine. Physical controllers, listening through speakers, Windows hardware and two remote players remain unverified.
