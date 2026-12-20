# Spike 1 — Boss Rush, Roguelike expansion and confirmed Run Cards

Status: resolved
Blocked by: none

## Career handoff

One newline-terminated ASCII line per confirmed combat attempt. After the literal `record: v12 `, read exactly 39 space-separated decimal integers. The first 26 retain v10 ordering. Both AI fields are mandatory even when zero.

```
record: v12 game run seed fight length survivors goal_earned hearts victory sweep difficulty stages ai items lineup goals finale pro_partner special twist_mask p1 p2 modifiers campaign guest gear boss_mode pro_speed stats_ok p1_kos p1_dealt p1_taken p1_deaths p2_kos p2_dealt p2_taken p2_deaths p1_pick p2_pick
```

- Game counts attempts excluding Sanctuary. Fight repeats on a continue. Preserve host/guest identity. Fields 21–22 grant fighter credit only on a full clear and otherwise read `-1 -1`. Keep Solo CPU partners out of the clear wall.
- Field 24 maps Classic, Adventure, Roguelike and Boss Rush to 0–3. Field 26 holds the current 24-bit mask on **every** Roguelike report, zero elsewhere. A purchase at Rest first appears on the following report. Bits 16–23 are Momentum Band, Iron Anchor, Scavenger Pack, Phoenix Feather, Blood Oath, Fragile Crown, Greed Pact and Soul Tax. Bits 20–23 are cursed. Boss Slayer uses medal bit 11.
- Fields 27–28 index bosses/off/all and standard/chill/fast. Field 29 is 0 or 1. If zero, ignore the eight zero placeholders that follow. Fields 30–37 are per-attempt deltas in stable seat order, with nearest-integer damage and 0/1 deaths. Saved is 1 minus deaths on valid attempts. Fields 38–39 are picks 0–25 or -1, independent of clear credit. Aggregate attempts including losses. The existing score log is cumulative and can differ from individually rounded sums.
- The temporary Python reader validates the line and keeps only fields 1–28. Spike 2 must retain the tail before importing real careers and extend build labels, synergies, medal restoration and launcher presentation. Keep legacy v10/v11 validation intact.

## Engine decisions

- Boss Rush reserves nine distinct themed Duos and rotates core Pro leaders through other partners. Every third fight and the finale have 2+2 stocks. Only the final encounter advances finale attempt stats. The fixed route skips market packets. The preset retains the selected length and the Make entry defaults to seven. Matching RL policies still require installed models.
- Each six-fight group has a unique Altar and a new shop relic. Relic Forge offers two standard upgrades alongside the existing Star Forge and Armory events. Decisions compare all four ownership bytes. Apply each shop discount once and keep free offers free.
- Combat bonuses multiply. Blood Oath stacks with Blitz on the team only and is removed once before goals and carryover. Phoenix uses the better 50% revival over Second Wind, then Bell heals both by 25%. Greed halves passive recovery with integer truncation, leaving Bell and Phoenix intact. Rollback corrections replace predictions before Score acceptance. An unavailable score never reuses the previous attempt.

## Changed files

- Engine and entry points — `Makefile`, `src/{awards,market,pair,run,score,setup}.hpp`, `src/run.cpp`, `tools/native/invite.py`, `tools/records.py`.
- Arena — `tools/arena/{draw,play,probe}.cpp`, `play.sh` and headers for decision prompts, field previews, gallery, journey, market art, meadow, medals, results, route map, rules, Sanctuary, upgrades and view state.
- Tests — C++ awards, classic, classic_room, HUD, roguelike, room_hearts, rules, score and setup. Python journey commands, records and `tests/room_records.py` verify preview and real paired logs.

## Verification on 2026-12-20

- `PATH="$PWD/.local/remote-env/bin:$PATH" make test` passed the native suite and 313 Python tests with no skips.
- `make test-hud` passed 2,452 headless frames at six resolutions with clipping and spacing checks.
- `make test-classic-room` passed 50 local simulation checks including Boss Rush, mismatch handling and v12 host/guest lines.
- `bash tools/arena/build.sh` linked Linux melee_source. The pinned third-party SlippiGame.h issued a typedef linkage warning.
- `python3 tools/next.py` and `git diff --check` passed. Physical controllers, remote machines and Windows builds remain untested here. No commit, distribution packaging or live career import.
