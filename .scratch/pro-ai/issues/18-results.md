# Keep the Pro teammate visible on result screens

Status: resolved
Blocked by: 17

## Player outcome

After a win or a loss I can tell whether the same trained partner will join me again. I never have to confirm for my Solo teammate.

## Acceptance checks

Show the applied partner marker on the scoreboard and the retry prompt, including while releasing controls after the recap. Check wins, losses, single-fight retries and ordinary or two-player prompts. Verify that the trained teammate stays on the next attempt. The recap and defeated teams should identify the same trained rivals as the route map, preserving Captain stock markers. Keep co-op and the ordinary CPU labels unchanged. Rebuild and verify both clients.

## Comments

- The isolated capture `play.seoCCX/final-loss-5.png` labels P2 twice as CPU, while the two recordings show the Pro Falco model still running at 18 frames. The roster and route use Pro.

- The prior binary completed `make solo ROUTE=first AI=adaptive PARTNER=pro` with P1 played by the isolated keyboard script. The 4:3 victory and recap captures showed both CPU tags on the partner and no Pro markers for Fox, Falco, Yoshi or Marth. `PYTHONPATH=tools python3 tools/full_classic.py .local/arena/play.seoCCX` independently passed 91,270 fighter states in 12 attempts and six portal visits. The two sides recorded the same 12 results and zero late model answers. `python3 tools/playtest_report.py --root .local/arena/play.seoCCX --json` reported scripted, 7/7, five continues, one goal earned, three Hearts spent and zero seat mismatches. Neither client registered a career.
- `tests/results.cpp` failed first on the trained P2 retry prompt. Reused the roster's applied marker for both P2 labels and checked the button state while the recap is closing. `tests/lineup.cpp` reproduced the missing trained names in the extracted history text. The recap and defeated teams now use the itinerary's named opponents, including both additional models and the existing Captain x2 mark. `make -s build/test-results build/test-lineup build/test-roster-prompt` and all three executables passed. The changes affect presentation only.
- Rebuilt from the local caches with `tools/arena/build.sh` and `make native-portable`. Both clients report `dc1c17c685495ed27697a704`. All six local policies, portable ZIP checks, isolated preflight and SHA-256 on the saved recovery pair passed.

- `COOP_TEST_PARTNER=1 COOP_TEST_BATTLE_INPUTS=1 COOP_TEST_ADAPTIVE=1 python3 tools/arena_window.py fight-solo` ran `make solo ROUTE=first AI=adaptive PARTNER=pro FIGHT=1` in `play.IluqhE`. Falco used the 18f model on both attempts. Both local clients agreed on 3,886 and 3,736 states and confirmed inputs against the two 22f rivals. Stand Together was missed on the first victory and met on the second. Both result positions showed PRO and P1 was the only confirmation. No career credit.
- Without `COOP_TEST_PARTNER`, `fight-solo` tests the ordinary Solo partner against the mixed Boss Duo (`play.1vZryt`). Falco's two markers stayed CPU. The win showed both rivals' two stocks, the 20f Pro Marth and all four stocks taken. The retry restored the same opening. Both recordings matched for 11,012 and 16,547 states and confirmed controls.

- Couch `COOP_TEST_PLUS=1055 COOP_TEST_BATTLE_INPUTS=1 python3 tools/arena_window.py fight-couch` (`play.FbvHpg`) used both virtual players against 18f Sheik and Luigi. Both attempts passed with 2,710 and 2,833 matching states. P1 readied, withdrew and let P2 ready alone. The screen showed P1 Confirm and P2 Undo. Only a second agreement retried. The ordinary adjacent `ROUTE=first python3 tools/arena_window.py fight-captain` (`play.9Pa0Gm`) showed the Balloon Club name with Kirby x2, Jigglypuff and an ordinary P2 CPU. Both recordings kept the 2:1 stock split on a win and the retry loss.

- `COOP_TEST_ADAPTIVE=1 COOP_TEST_BATTLE_INPUTS=1 python3 tools/arena_window.py fight-couch` (`play.GIjDTR`) tested the guide's First opener with 3,332 and 4,849 matching states and two sets of attack inputs. A private copy of the keyboard test skipped the partner change to exercise the exact `make solo ROUTE=first SEED=112 AI=adaptive+ PARTNER=pro FIGHT=1` command (`play.Cb25HP`). It verified the original Falco model, Luigi and Sheik, a loss screen with both Pro labels, and a retry. Both recordings matched for 10,053 and 5,546 states. A separate check of the saved replays for all six practice sessions verified 88,727 combat states, confirmed controls, 0% openings, stock counts, no late model decisions and no career credit across 12 attempts.

- `COOP_TEST_SCOUT=1 python3 tools/arena_window.py pro-solo` (`play.UbYR5W`) cleared all seven fights from a normal 0% start with only scripted P1 keyboard input. Checked the map and scrolled to the finale. The defeated teams after fight three showed both trained rivals in the opener, separate from two ordinary teams. Opening the guide did not change a vote. The full-run continue, victory screen and the 4:3 results and recap all showed the trained teammate or trained opponents in their correct places. Both clients agreed on 2,467 follower events in fight three.
- The clean exit, `PYTHONPATH=tools python3 tools/full_classic.py .local/arena/play.UbYR5W` and the JSON playtest report confirmed 117,632 combat states with matching inputs, 14 rivals, 15 attempts, six portal visits and eight continues. Each side confirmed 21 scenes and recorded 15 identical results. No career or late decisions. The longest observed Wait in the winning finale was 121 frames on Falco. Singles models can pause and the real feel still needs a human test.
- The full `make test` suite (including 181 Python tests), `make test-pads test-classic-room test-desktop-pads` and `make test-classic-presets test-journey-presets` passed, including 27,216 presets in each campaign. All gameplay above used software graphics on disposable displays.
