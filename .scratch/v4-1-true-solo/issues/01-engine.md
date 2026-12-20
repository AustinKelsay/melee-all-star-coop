# True Solo campaign, Arena and run cards

Status: resolved
Blocked by: none

## Player outcome

Start Solo alone and choose Pure 1v1 or Classic Outnumbered. CPU and Pro partners remain available for doubles.

## Acceptance checks

Verify layouts in the Linux host, local-only settings, single-player progression and results, all HUD sizes, career records and backwards compatibility.

## Comments

Implemented against `feat/v4-1-true-solo` at `8b251f7`. Changes remain uncommitted for Neon. No distribution archives or live career or launcher settings were written.

### Behavior and tuning for review

- `make solo` and `tools/arena/play.sh .local/disc.iso --solo` default to `PARTNER=none SOLO_SCALING=1v1`. Select `SOLO_SCALING=outnumbered` to escalate. Explicit `PARTNER=cpu` or `PARTNER=pro` keeps AI doubles. True Solo uses the single-fighter campaign grid. The native doubles select expects two fighters.
- Pure 1v1 gives ordinary rivals one stock, Captains, milestones and Boss Rush rivals two, Elite finalists two and Encore or Boss finalists three. Outnumbered gives 1 / 2 / 3 rivals in groups of 2 / 3 / 2, 4 / 5 / 4 or 8 / 9 / 8 fights. Two-rival Captains outside Boss Rush get 2 + 1. Other waves get one stock per rival. The third enemy is a distinct CPU capped at level 5. These are provisional balance choices.
- The two local Arena instances retain two rollback owners. The final game block determines active fighters and report teams. Ports 2 and 3 can use their owners' secondary inputs. Port 1 is empty until a third enemy enters. The game controls that CPU. Sanctuary keeps port 0 alone. Empty slots have type 3 and zero stocks. A mirrored input on the hidden instance keeps the existing local protocol, with P1 alone deciding.
- Solo goals use Guard P1, Light Feet, Quick Clear, Sprint, Full Credit and, against multiple rivals, Stay Close. Full Credit counts final eliminations. Stay Close measures the time between first and last elimination. Goals use an independent random stream. Enrage needs a trained rival that can remain after a stock loss.
- True Solo removes Shared Heart, Rescue Bell and Phoenix Feather. The Star Forge pairs Coin Charm with Second Wind. If Wind is owned, it substitutes Iron Anchor, then a Heart if both are owned. Fighting Spirit pays 15% below 100% and Second Serving adds 10%. Second Wind pays 25% at 80% or above. Both effects stack between 80% and 99%. All nine synergies remain available with goals enabled.

### Spike 2 contract

Keep every existing doubles settings string byte-identical. Only True Solo writes all 15 hyphen-delimited fields. The order is `length difficulty seed stages ai items lineup goals finale mode special modifiers boss_mode pro_speed solo_format`. Default explicit tail is `classic-off-std-bosses-standard-1v1`. Field 15 is `1v1` or `outnumbered`. Python `native.invite.local_settings(spec, partner, scaling)` expands a short spec, and C++ `Classic::parse` verifies canonical spelling. Both invite directions reject True Solo. Couch and network matches remain doubles.

Every career event uses ASCII `record: v13 ` followed by exactly 40 space-separated decimal integers and a newline. Fields 1–39 are the v12 sequence. The first line below is 1–10, then 11–20, 21–30 and 31–40.

```text
game run seed fight length survivors goal_earned hearts victory sweep
difficulty stages ai items lineup goals finale pro_partner special twist_mask
p1 p2 modifiers campaign guest upgrades boss_mode pro_speed stats_ok p1_kos
p1_dealt p1_taken p1_deaths p2_kos p2_dealt p2_taken p2_deaths p1_pick p2_pick solo_format
```

- Format 0 covers co-op and AI-partner doubles. Format 1 is Pure 1v1 and 2 is Classic Outnumbered. The temporary parser maps v1–v12 to 0. The existing SQLite events column holds a variable-width string and needs no migration.
- `game` excludes Sanctuary visits. `fight` may repeat after a continue. `campaign` is Classic 0, Adventure 1, Roguelike 2 or Boss Rush 3. `upgrades` is the 24-bit inventory mask. `stats_ok` signals complete per-attempt replay data. Dealt and taken are rounded to integer percent.
- True Solo always has `pro_partner=guest=0`, `survivors=0|1`, `p1_deaths=1-survivors`, `p2=p2_pick=-1` and all four P2 counters zero. `p1_pick` is the locked menu ID from 0 to 25. `p1` is that ID only on a full clear, otherwise -1. Single Fight practice and Sanctuary emit no career event.
- Keep the launcher’s legacy Solo + CPU and Solo + Pro selections explicit when invoking the new CLI. Carry the format into launcher configuration, presets, Run Codes, recent-run replay and platform launch paths. The temporary records integration separates personal bests, preserves old CLI replay commands, exposes numeric `soloFormat` on new solo cards, and suppresses a misleading doubles Run Code until the launcher codec supports the format. The compatibility P2 stats object is zeroed. Hide its row for either nonzero format.
- Example from the longer Pure 1v1 run follows.

```text
record: v13 1 1 33811 1 7 0 0 2 0 0 0 0 3 0 0 0 0 0 0 15 -1 -1 0 0 0 0 2 0 1 0 11 90 1 0 0 0 0 2 -1 1
```

### Verification

- With `PATH="$PWD/.local/remote-env/bin:$PATH"`, `make test` passed all C++ checks and 320 Python tests with no skips. `make test-hud` passed 2,650 headless overlay frames at 640×480, 960×720, 896×504, 1152×648, 1280×720 and 1920×1080. `make test-classic-room` passed 53 checks including the three Solo fixtures and existing paired cases. The HUD tests check layout and text, without certifying pixel-perfect native graphics.
- `bash tools/arena/build.sh` compiled and linked the Linux `melee_source` target against the pinned upstream. An upstream SlippiGame.h typedef warning appeared during the full compile. The final incremental compile and link completed without warnings. `.local/host/native.version` and `python3 tools/native/invite.py` both gave `cf4ca32081f9c96854d716c0` after the final history and level-label edits. Replaying the patch series into a separate temporary Git index from the pinned commit reproduced the runtime Slippi sources.
- `bwrap --ro-bind / / -- python3 tools/records.py` returned 75 wins, 2 clears and 13 bonus Hearts. The live tests used disposable `LAST_HEART_RECORDS_ROOT` directories. Virtual clients emit test lines without a registration marker.
- A temporary C++ harness built against both `git archive v4.0.0 src` and the working sources round-tripped 120,960 doubles settings per version. `cmp` found the full outputs byte-identical. The solo tests also buy the two prerequisites for each of the nine synergies in real seeded runs, check the resulting effects for Second Wind and Second Serving and exercise both sides of the 600-frame Stay Close limit.
- Four v13 records from the live tests were imported into an isolated temporary SQLite database. Reading twice kept four runs, two wins and two bonus Hearts, with both formats preserved and no P2 row in the text cards. Two separate synthetic seven-fight v13 clears also verified one fighter credit and one Clean Sweep per format.

### Live Linux results

Each run used two private local clients, Xvfb with virtual keyboard input, `COOP_VIRTUAL=1 SANCTUARY=walk MELEE_PRO_AI_BOSS=1 PARTNER=none`, and `tools/arena/play.sh .local/disc.iso --solo SPEC [FIGHT]`. The driver selected Fox, played C-stick attacks and stopped the clients after results or after fight 2 loaded. These are live local Melee runs. No external matchmaking, separate Dolphin binary, physical controller, Windows or remote peer was tested.

The Pro specs used `7-easy-SEED-POOL-pro-off-shuffle-classic-elite-classic-off-std-all-standard`. The first two ran as campaigns. Fights 3 and 6 were reached directly with Single Fight. All four ended in a P1 loss through a stable ReportGame with end method 3. Both clients agreed on the setup hash, score, every recorded post-frame state and last attacker. Recomputing damage and KOs from the two finalized Slippi recordings using `tools/arena_replay.py` matched the score within 0.01%. The P2 row stayed zero in diagnostic logs.

| Format and fight | Seed and pool | Port types 0–3 | Setup hash | Frames | P1 dealt / taken | Matching post-frames |
| --- | --- | --- | --- | --- | --- | --- |
| Pure 1v1 #1 | 33811 curated | 0 3 0 3 | 78fcb1a2881471d8 | 1265 | 11.46 / 90.04 | 2512 |
| Outnumbered #1 | 33811 curated | 0 3 0 3 | 78fcb1a2881471d8 | 704 | 26.46 / 39.06 | 1390 |
| Outnumbered #3 | 33 competitive | 0 3 0 0 | d8b68cc71832ba4b | 686 | 58.65 / 46.79 | 2031 |
| Outnumbered #6 | 210 competitive | 0 1 0 0 | 7d4ac0673bbb53f6 | 721 | 63.51 / 59.64 | 2848 |

The dual-policy cases loaded Fox Cody and Falco Mang0 on opposite owners. Pure 1v1 used P3 Fox Cody alone with P4 disabled. The 1v3 replay credited P1 with 26.10 damage against port 1, 27.45 against port 2 and 9.96 against port 3. An earlier 1v2 replay also confirmed one P1 KO and 39.00 dealt. Both campaign records passed the v13 parser and progression checks with format 1 and 2 respectively.

Selected log lines from the 1v3 run follow.

```text
solo: game 1 port 0 type 0 team 0 fighter 2 stocks 1 level 1
solo: game 1 port 1 type 1 team 1 fighter 15 stocks 1 level 5
solo: game 1 port 2 type 0 team 1 fighter 2 stocks 1 level 5
solo: game 1 port 3 type 0 team 1 fighter 20 stocks 1 level 5
setup hash 7d4ac0673bbb53f6: every peer that checks agrees
score: game 1 cpu outs 0 | 0 KO 63.51 dealt 59.64 taken | 0 KO 0.00 dealt 0.00 taken
slippi: game report: mode 2, 721 frames, game 1, tiebreak 0, winner -1, end 3, lras -1, stage 8
```

All four matches completed with zero reported desyncs or rollback corrections. Slippi reported nonzero stall counters under software rendering, 8–10 on the visible clients and 2,399–3,123 on the headless peers. They continued advancing and agreed on the recordings. The test establishes completion and agreement. It cannot establish zero waits or hardware latency.

Temporary raw log roots follow. Each contains `0/output`, `1/output` and the two `Encounter-001.slp` recordings. These local artifacts are disposable.

```text
/tmp/lh-duel-ron0ecoj/arena/play.b852jJ
/tmp/lh-out-1_lmabyq/arena/play.gQoyTO
/tmp/lh-pair-6b_8tpkn/arena/play.DMocns
/tmp/lh-wave-2v2z5rz0/arena/play.VfffTY
```

### Live Sanctuary checks

With `7-easy-33811-curated-vanilla` in Pure 1v1, Fox defeated the original CPU, then walked through stage 85. Both visits had exactly one fighter in both replays, no HUD update for P2, end method 6, zero desyncs and a new matching setup hash for fight two. The two vote columns in the trace are mirrored for the hidden client.

- Heal, undo and heal again in `/tmp/lh-room-lssrvmbu/arena/play.eMMYUS` earned one KO, 142.42% dealt and 39.53% taken. ReportGame carried 39%. The HUD counted down to zero. The 385-frame Sanctuary visit had 376 matching post-frames with hash `d2a15f2205c688d1`.
- Save in `/tmp/lh-room-h1cyo__k/arena/play.575z9d` earned one KO, 117.31% dealt and 8.22% taken. Walking straight to the exit kept 8% and all three Hearts. The 236-frame visit had 227 matching post-frames with hash `04c382e43e098c98`.

```text
solo: game 2 port 0 type 0 team 0 fighter 2 stocks 1 level 1
solo: game 2 port 1 type 3 team 0 fighter 20 stocks 0 level 1
solo: game 2 port 2 type 3 team 1 fighter 6 stocks 0 level 5
solo: game 2 port 3 type 3 team 1 fighter 1 stocks 0 level 5
sanctuary: votes 1 1 frame 51
sanctuary: votes 0 0 frame 111
sanctuary: votes 1 1 frame 162
sanctuary: portal visit 1, next fight 2
coop: next A 0 B 0 hearts 2
```

### Final build recheck

The long fights and both Sanctuary traces above used `6924f85b2c2cbd222609b6de`. After the history, level and goal label fixes, the rebuilt host repeated all three team sizes with the same setup hashes. The driver walked offstage to exercise rapid defeat. The 253-, 252- and 223-frame fights finished with zero desyncs. Both recordings agreed on all 488, 729 and 856 post-frames respectively. Pure 1v1 emitted a valid v13 event again.

```text
/tmp/lh-duel-9a4xjpa_/arena/play.NZivkg
/tmp/lh-pair-0ioxkxc9/arena/play.11CKIL
/tmp/lh-wave-lmj5zjy9/arena/play.IG7WYY
```

The rebuilt host also completed a fresh Sanctuary visit at `/tmp/lh-room-y7gtgfcl/arena/play.vbhQFB`. The victory recorded one KO, 61.80% dealt and 0% taken. Only port 0 appeared across 436 matching Sanctuary post-frames. The heal, undo and re-heal registered at frames 69, 144 and 209, and the portal loaded fight two with two Hearts. The earlier 39% case verifies actual damage recovery.

`python3 tools/next.py` validated the ticket graph. `git diff --check` passed. No changes are staged.

### Changed files

- Repository root — `Makefile`
- `src/` — `awards.hpp`, `market.hpp`, `pair.hpp`, `panel.hpp`, `portal.hpp`, `run.cpp`, `run.hpp`, `score.hpp`, `setup.hpp`
- `tools/arena/` — `canvas.hpp`, `decision_prompt.hpp`, `draw.cpp`, `field_preview.hpp`, `gallery.hpp`, `goal_text.hpp`, `host.patch`, `journey.hpp`, `market_art.hpp`, `meadow.hpp`, `partner.hpp`, `play.cpp`, `play.sh`, `pro-ai.patch`, `pro_plan.hpp`, `probe.cpp`, `probe.hpp`, `recap.hpp`, `recovery.hpp`, `rest_hud.hpp`, `result_prompt.hpp`, `results.hpp`, `roster_prompt.hpp`, `route_map.hpp`, `rules.hpp`, `rules_text.hpp`, `sanctuary.hpp`, `select.hpp`, `sweep_prompt.hpp`, `upgrade_text.hpp`, `view.hpp`
- `tools/native/` — `invite.py`
- `tools/` — `records.py`
- `tests/` — `adventure.cpp`, `awards.cpp`, `classic.cpp`, `classic_room.cpp`, `controllers.cpp`, `finale.cpp`, `hud.cpp`, `lineup.cpp`, `matchup.cpp`, `partner.cpp`, `portal.cpp`, `roguelike.cpp`, `room_records.py`, `rules.cpp`, `score.cpp`, `setup.cpp`, `test_records.py`
- This handoff is the only new ticket in `.scratch/v4-1-true-solo/issues/`. Earlier untracked v3 ticket folders were left alone.
