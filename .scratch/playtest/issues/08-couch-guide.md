# Let either couch player inspect the playable Sanctuary without accidental inputs

Status: resolved
Blocked by: campaign/99

## Acceptance checks

Drive two virtual controllers through the actual controller path in a playable Rest. Check the guide from P1 and P2, team stats, route browsing, competing inputs, releasing Z with the other player still holding an input, and the first deliberate movement or pickup after returning to neutral. Include a private game rehearsal with both input streams. Check Solo and the branch guides for regressions. No live hardware or external connections.

## Comments

The per-player guide model, a Solo input stream on port 4 and a two-controller shop are covered. The existing couch window rehearsal opens the roster from P2 with keys. The combined two-controller path into the room and back was missing from the harness. This is a coverage gap. No gameplay defect assumed.

### Controller and replay evidence

- Before the fix, `COOP_TEST_COUCH_GUIDE=1 COOP_TEST_CLASSIC=1 COOP_TEST_STATS=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_AUDIO=1 python3 tools/arena_window.py practice` failed in play.LxTHom. Releasing P2's guide while P1 held C-up let 29 C-stick samples through. Releasing P1's guide with P2 still shielding also reached gameplay. Both replays showed attacks or shields during the intended idle period. The menu's busy check did not see these gameplay inputs.
- `make -j3 test test-pads test-classic-room test-desktop-pads test-journey-presets test-classic-presets` passed, including 109 Python tests and 7,776 presets in each campaign. Rechecked `make test-pads` after combining the two release cases. Each virtual SDL controller opened the guide and owned the roster, route and team pages. Fresh movement worked after release. Solo port 4 and the two Roguelike gear and shop cases passed. The fixture uses -32768 for an idle SDL virtual trigger.
- `JOBS=5 tools/arena/build.sh`, `UV_OFFLINE=1 make native-preflight` and `UV_OFFLINE=1 JOBS=4 make native-portable` passed. Matching pair `40feeffbf0b0da60239ef317`. All window checks used isolated virtual displays and inputs with disposable profiles, `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 SANCTUARY=walk`.
- Repeating the first command after the fix (play.Iibfb7), both recordings kept both players in idle action 14 for all 320 frames before the deliberate first pickup. No C-stick deflection or early vote. Checked both players' roster, map and stats captures. `COOP_TEST_STATS=1 COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 COOP_TEST_CROUCH_PICKUP=1 python3 tools/arena_window.py setup` passed with unassisted Solo combat driven by test keys (play.1N9hqh).
- `COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_STATS=1 tools/native/wine.sh native` passed in native.i2by78c5. A fresh local extraction of the Windows guest and the Linux host agreed on Rest, the reversed and reapplied heal, and fight 2 at 0% / 8%, three Hearts. Simulated regional link, 443 drops, 999 rollbacks including 33 in Rest. Scripted combat here and in couch Practice. No physical pads, speakers, Windows hardware, remote friend or external link.

- The short documented `COOP_TEST_COUCH_GUIDE=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_AUDIO=1 python3 tools/arena_window.py practice` command also passed with no separate Classic, room or stats overrides (play.jaRXrF). It rejects Solo and conflicting pickup fixtures at the command line.
