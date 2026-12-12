# Walk into the portal as your fighter

Status: resolved

Blocked by: 12

## Acceptance checks

Run and jump as the selected fighters in an in-engine Rest between Classic fights. Show the destination in the room. A menu confirmation cannot advance. Solo needs only P1 on the portal. Test both human seats on the portal and document how the installed stage handles each one. Show a real entrance, movement and departure to the expected fight. Never count a visit as a win, loss, continue, challenge or record. Keep the prior build available until verified.

## Comments

- The earlier Rest menu missed the owner's requirement to move as a fighter and actually enter the portal. The opt-in local version loads the installed game's Rest stage between fights. The stage triggers method 6 for P1. P2 can run right through and keep exploring. Tested each separately, then both in the same visit. P1 leads the exit in this preview. The proposed shared dwell would require different stage logic. Solo's partner waits at the tree.
- The room previews a heal after 24 crouch frames. Either player can choose by location and undo. No inventory change is made until a stable portal report. No physical pickups yet. The native Ready, Go and Game announcements and decorative trophies remain. The map and team history are still in the default ballot. Continue with tickets 25 and 26 before the gallery.
- `make -j4 test test-pads test-classic-room` passed including held inputs, repeats, interrupted visits, stale reports, zero Hearts, ordinary online ballots and paired campaign simulations. `tools/arena/build.sh`, `make native-portable`, `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed on 6cba7cecb201c44f667aa203. The previous verified pair remains available at 059357e.
- `SANCTUARY=walk COOP_TEST_CLASSIC=1 COOP_CAPTURE=1 python3 tools/arena_window.py practice` passed on a private Xvfb display with two local Linux engines. Both recorded identical Rest states, two active players, running and jumping, no enemies. Pressing attack did not leave. The portal loaded the seeded second team with 0% and 8% and three Hearts. An independent P2 crouch at the trophies gave 5% and 0% and three Hearts. Skipping the heal gave 5% and 8% with all four Hearts.
- Recorded unassisted Solo using the setup test's rules and an isolated virtual profile. After a P1 KO, 100% and 109% became 0% and 109% with two Hearts left. Ran `arena_window.verify_portal` on both the Solo and shared recordings. The checks compare the full Rest replays and opening states of the next fight. The recordings stop during fight two. The Solo launch emitted one combat record and no Rest record. No live career was touched. Reproduce using the same flags with `setup` instead of `practice`.
- Local silent clips and stills are under `dist/Playable-Sanctuary`. No remote human, physical pad or Wine test of the room. Paired builds retain the standard ballot.
