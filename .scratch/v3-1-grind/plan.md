# The Last Heart v3.1 — Overnight Grind Plan (Tracks 1, 2, and 4)

Branch: `feature/gui-launcher` (base `6ee3ace`)

## Goal
Deliver, verify, rebuild (Linux + Windows), and document three high-fun vertical slices with zero rollback desyncs and 100% backward compatibility for existing seeds:

1. **Track 1 — Roguelike 2.0 (Real Combat-Changing Builds & One-Fight Tonics)**
   - Widen `campaign::Inventory::owned` to `uint16_t` (bits 0..11) + `uint8_t next_tonic` (`0=none, 1=giant, 2=metal`), serialized in `DecisionExchange` (`src/pair.hpp`, packet stays `<= 128` bytes).
   - 4 permanent Combat Relics (bits 8..11):
     - `Good::spark` ("Power Badge", 3c): `+15%` team attack (`attack *= 1.15f`).
     - `Good::glass` ("Glass Cannon", 4c): `+30%` team attack, `-13%` defense (`attack *= 1.30f`, `defense *= 0.87f`).
     - `Good::titan` ("Titan Armor", 5c): `+25%` knockback defense (`defense *= 1.25f`).
     - `Good::berserk` ("Clutch Fang", 4c): `+25%` team attack when `hearts <= 1` or either player starts `>= 80%`.
   - 2 one-fight Sanctuary Tonics (stored in `Inventory::next_tonic`, applied for next fight, cleared on fight WIN so continues preserve them):
     - `Good::giant_brew` ("Giant Brew", 3c): Both players fight Giant (`size=2, scale=1.45f, attack *= 1.20f`).
     - `Good::metal_brew` ("Metal Tonic", 3c): Both players fight Metal (`base+0x0c |= 0x20`).
   - 2 derived Build Synergies (zero extra state):
     - **Juggernaut** (`glass` + `titan`): cancels Glass Cannon's defense penalty (`defense = 1.25f`) and adds `+10%` more attack.
     - **Last Stand** (`berserk` + (`wind` or `bell`)): while Clutch Fang is active, also grants `+15%` defense (`defense *= 1.15f`).
   - Deterministic application in `campaign::apply_rules()` (`tools/arena/rules.hpp`) for P1 & P2 (ports 0 & 1) before `setup_lobby` hashes the match block.
   - Shop rotation in `deal_markets()`, vector icons in `tools/arena/market_art.hpp`, 3x4 `draw_pack` upgrade grid + active tonic/synergy badges, and full `active_bonuses()` surfacing across Combat HUD, Sanctuary, and VS Card.

2. **Track 2 — Event-Match Twists 2.0 & Classic Chaos Stages**
   - `StagePool::chaos` (`"chaos"`, `"Classic Chaos"`): 10 iconic Melee stages accepted by `yougame::lobby::stage_ok`:
     - Corneria (7), Hyrule Temple (14), Brinstar (6), Mute City (10), Onett (9), Green Greens (17), Peach's Castle (4), Kongo Jungle (5), Jungle Japes (12), Great Bay (13), plus Final Destination (32) for the Finale.
     - Pro AI safety: `Encounter::pilot()` returns `nullptr` on non-standard Chaos stages (outside `{3, 8, 28, 29, 30, 31, 32}`) so Melee's native/20XX AI handles caves, moving platforms, and hazards cleanly.
   - 2 new Event-Match Twists (preserving legacy bits 0..4, adding bits 5..6, `all_twists = 0x7f`):
     - `Twist::blitz` (`0x20`, "HIGH-% BLITZ"): All 4 fighters start `+60%` higher (`carryover + 60%` for P1/P2, `60%` for rivals). `probe.cpp` cleanly subtracts the `60%` blitz bonus from P1/P2 finish damage before `Run::finish` and goal evaluation so carryover & damage-gain goals remain accurate.
     - `Twist::hyper` (`0x40`, "HYPER BRAWL"): Explosive `1.35x` Attack and `0.80x` Defense for all 4 fighters (stacks multiplicatively with Roguelike relics; works with Pro AI too).
   - Hex twist mask extended cleanly to `0x01..0x7f` across `src/run.cpp`, `src/setup.hpp`, `tools/arena/rules_text.hpp`, `tools/arena/play.sh`, `tools/native/invite.py`, `tools/launcher/modes.py`, and `tools/launcher/ui/index.html`.

3. **Track 4 — Expanded Pro AI (Captain Falcon + Pre-Warm) & Windows Solo/Couch Parity**
   - **Captain Falcon (Wizzrobe):** Benchmark `cptfalcon_d21_wizzrobe_v1_b50.onnx`, add `{0, 2, 5}` to `extra_pilots` (`src/run.hpp`), add `cptfalcon_d21_wizzrobe_v1_b50.onnx` to `EXTRA` in `tools/native/pro_ai.py`, update `modes.py`, `rules_text.hpp`, `Models.cmd`, and `bench_pro_ai.cpp` parity hashes.
   - **ONNX Session Pre-Warming:** Add `phillip_ai::prewarm(unsigned pro, int character)` in `tools/arena/pro-ai.patch` to initialize upcoming fight/partner ONNX sessions asynchronously during CSS / Sanctuary / VS card so Fight 1 has 0 ms load hitch.
   - **Windows Solo & Couch Co-op:** Implement Win32 shared memory (`CreateFileMappingA`/`MapViewOfFile` via `COOP_SEATS_NAME`) in `tools/arena/play.cpp`, add `launch_local()` to `tools/native/windows.py` (Seat 0 visible + Seat 1 headless on loopback UDP), and enable Windows Solo & Couch in `tools/launcher/session.py`.

4. **Verification, Builds, Rehearsals & Guide PDF**
   - Full C++ & Python unit suites (0 skips), headless HUD captures at 4 resolutions, Pro AI & HUD benchmarks, Linux & Windows cross-build, portable ZIP & Guest Prompt refresh, Linux ↔ Windows (Wine) 3-fight rollback rehearsal + Wine Windows Solo/Couch rehearsal, and 12-page Player Guide PDF update + visual QA.
