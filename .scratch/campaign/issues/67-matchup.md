# Play one selected fight with normal controls

Status: resolved

Blocked by: 65

## Acceptance checks

Make the featured Boss Duo fight directly playable in Solo and couch Classic. Let players select a numbered matchup on other seeded routes too. Play with the correct CPU levels, AI, item rules, goal and stocks at 0%. Let the player try again. Isolate this from assisted rehearsals, normal Run progression, online play and career credit. Preserve the morning pair.

## Comments

For the December 12 practice pass. Start with the actual seeded route preview from ticket 65. Keep normal launches unchanged. Include the exact play command and verification limits here.

- Resumed after the scheduled window on the owner's direct request. A failing single-fight test reproduced entry to Rest on a nonfinal win. Selecting one matchup now ends at the result, accepts fresh confirmations and starts the same matchup at 0% after a win or loss. The launch test rejected missing support and now checks bounds, incompatible modes, overrides and unchanged assisted Practice. The settings test covers selecting and cancelling a different fight.
- Use `make solo ROUTE=boss FIGHT=final` or `make classic ROUTE=doubles FIGHT=10`. Press Y before Ready to edit the fight. The seeded route still determines opponent levels, stocks, AI, stage and goal. Clean Sweep, career registration, record events, awards, healing and automatic play stay out of this mode.
- Rebuilt Linux and Windows with `tools/arena/build.sh` and `UV_OFFLINE=1 make native-portable` using the prepared local caches. Preflight and ZIP validation agreed on 392ead8e10ba011b5d4b5d01. `make -j4 test test-pads test-classic-room test-classic-presets` passed, including 82 Python tests, virtual pads, all 45 fight positions across three lengths and 7,776 presets.
- `COOP_CAPTURE=1 python3 tools/arena_window.py fight-couch` started on fight 9 and selected fight 10 in settings. Two losses on Battlefield, two human slots moving separately, level 7 rivals, Full Credit, 20XX on and one retry after both confirmations. The first verification pass hit a Python iteration error. Corrected it and verified both pairs of recordings in .local/arena/play.cLcAbT. Three altered copies failed on a career marker, a guest fight number and an injected career event.
- A separate unassisted Solo opener on the Boss route won with both KOs by the CPU partner. P1 fell and Fast Friends was missed. Both first recordings in .local/arena/play.Mxoss5 matched, no career credit or Sanctuary, and game 2 started on the same fight. Checked the 4:3 and wide lobby, goal and result images. The silent 18-second Solo clip in dist/Fight-Practice/Boss-Duo.mp4 is from isolated software rendering with scripted keyboard movement. No physical test.
- The first finale test stopped mid-retry. A complete fresh `COOP_CAPTURE=1 python3 tools/arena_window.py fight-solo` passed in .local/arena/play.iJf9vc. Both recordings matched on each of the two losses, including actual keyboard movement, CPU teammate, Vanilla AI, Curated items and one stock per player against two each on level 6 Peach and Marth. The opener win test also completed a second attempt, a loss with both recordings matching. Normal Classic and Wine follow in ticket 68.
