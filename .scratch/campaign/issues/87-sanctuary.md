# Give the playable Sanctuary clearer pickup, healing and exit feedback

Status: resolved
Blocked by: 82, 83, 86

## Acceptance checks

Catch a delayed pickup at the edge without grabbing on an ordinary attack or redirecting a heal. Show the recipient's current damage, especially at 0%. Reduce duplicated prompts and react to the exit leader. Use distinct local sounds for a pickup request, heal, undo and confirmed portal. Keep split warnings and undo, both layouts, existing costs and the game's own exit timing. Check Solo, couch and private play.

## Comments

The original recordings show vote details repeated on both the Heart and side panel. P1 and P2 overlap at spawn. The original input code consumes an A press while near the Heart but discards it if the fighter leaves during input delay. The game still owns the portal. The installed host has no supported safe item spawn and undo as recorded in ticket 71.

## Changes and checks

- The new edge test failed against the old room. A fresh, captured A can now land up to four continuous replay frames after leaving a Heart. An ordinary A, a gap, a held crouch or a pending proposal gets no extra reach. A second failing test caught an early version that could change a pending proposal. The corrected tests pass.
- Hearts show their recipient and damage or FULL. The button and sparkle appear when available. Show both votes only when teammates request different heals. The named leader lights the portal and the stage still decides the exit. No extra input, change in cost or physical pickup item.
- Four short synthesized cues share the host volume. Tests cover stereo samples, mute, ending, distinct output and nonrepetition on float and signed 16-bit paths. The room driver checks cue order when COOP_TEST_AUDIO=1.
- An early Linux build passed the scripted couch split, proposal, heal, undo, reacceptance and exit (play.33JNsa). The film shows the leader approaching the beam and the next matchup. Verified eight sound requests including one departure, with none on the split. The first simultaneous Solo attempt captured the wrong test window and was discarded. Subsequent starts were staggered and checked on separate virtual displays.
- Kept the earlier Linux fallback in ignored .local/fallback-6e8a15b and the corresponding Windows archive under dist with the commit suffix. No game data in this commit.

## Final pair

- Built with `JOBS=4 tools/arena/build.sh` and `UV_OFFLINE=1 JOBS=4 make native-portable`. Linux preflight and ZIP verification agree on `fe741a0a2c23f004846905e4`. Passed `make -j3 test test-pads test-classic-room test-classic-presets`, including 90 Python tests and 7,776 presets.
- All rehearsals used `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 SANCTUARY=walk` and disposable profiles. Solo with `COOP_TEST_AUDIO=1 COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 COOP_TEST_CROUCH_PICKUP=1 python3 tools/arena_window.py setup` passed (play.hulDJ4). Reviewed both layouts. Started with 100% and 59%, healed during a crouch, undid, used a fresh crouch and carried 0% and 59% with three Hearts. Rechecked both replays with the cue order assertion. Heal, undo, heal and exit each fired once per action.
- `COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 tools/native/wine.sh native` passed with the freshly extracted guest (native.8fp_9fbu). Both clients confirmed the two fights and room. Four Hearts became three, P1 healed from 5% and P2 kept 8%. Isolated simulated link with 399 drops and 1,000 rollbacks including 31 inside Sanctuary, seven frames maximum.
- Scripted inputs only. No live peer, physical pad, Windows hardware or speaker timing check. Wine had no physical sound device. The Solo software renderer reported 2,384 ms of held effects samples in total and zero blocks dropped. Cue checks do not establish audible sync.
- Final couch run with `COOP_TEST_AUDIO=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_WALK_SPLIT=1 python3 tools/arena_window.py practice` passed (play.B4BdiO). Checked both layouts, the split reset with four Hearts, accepted heal and undo, all eight cue requests and fight two with three Hearts.
