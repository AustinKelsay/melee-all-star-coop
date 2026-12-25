# Campaign scenes in the private game build

Status: resolved
Blocked by: 07

## Player outcome
Enter Last Heart with a controller, choose rules and partner at the roster, see the next fight and Target Rush on stage, follow the run in combat and see the team at the ending.

## Acceptance checks
Rebuild the pinned private libraries, exercise the flow with scripted input and check the fallback and network agreement.

## Comments
- Claimed for the five requested areas. Preserve the previous playable binaries and user settings.
- The test for next opponents failed before the new scene fields existed. The stage now uses joints 58–60. Target Rush and the exit share a stage draw object. A confirmed fifth touch reuses a station model for a short reward flight, even if the visit began with no Hearts. The existing portal collision and co-op agreement rules stay in charge.
- Rebuilt with make engine-rooms and make build/last-heart-home. The desktop shortcut still points to this checkout. The first result texture test exposed an invalid GX address. Copying the decoded pose into aligned game storage fixed it. The first screenshots exposed Arena side panels and a rules heading over the portraits. Corrected both, then covered the stock rules heading with the campaign and seed.
- On private Xvfb displays ran COOP_GAME_MENU=1 make test-home-window. Selected Solo, changed Normal to Hard, placed a coin and started combat. Added COOP_TEST_PARTNER=1 to change the partner and strength. Verified the applied CPU pick and level 8. Also ran COOP_STAGE_OBJECTS=0 COOP_GAME_MENU=0 make test-home-window for missing-disc recovery, Solo, Couch, focus, resizing and re-entry. A separate keyboard rehearsal reached Online Co-op from the game menu.
- Ran COOP_CAPTURE=1 SANCTUARY=walk python3 tools/arena_window.py with practice, milestone, clear and encore in separate virtual sessions. Used COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_OBJECTS=1 for practice. Saw previews and trophies, verified a heal and undo, two portal departures, a third room with targets, victory poses, recap, both players confirming a fresh Run, a withdrawn Continue vote, retry and Game Over. The finale rehearsals skip the preceding fights. The five-target award, timeout, empty inventory, duplicate input and visual lifetime were exercised in offline tests.
- make -j4 test test-classic-room test-pads test-desktop-pads passed including 332 Python tests. make native-portable and make native-preflight produced matching build 851f5aa3ae16729a5b0c1c71. The previous local binaries and ZIP are backed up in the ignored development directory.
- Linux quick play uses the game renderer in an embedded window. Changing seat layout starts a fresh session. The host still operates the controller and campaign state, online setup, advanced launcher, detailed guides and recap. Poses are still frames from the local disc. Windows keeps its existing launcher. Physical pads, live audio, a physical Windows computer and remote players remain untested.
- make native-kit and tools/native/check-kit.sh passed a fresh extraction and CMake configuration. make test-home-online passed a loopback lobby on two Xvfb displays, guest Back, and a second Run in the same room.
- Final COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_OBJECTS=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native passed on Linux and the packaged Windows guest under Wine. With 250 simulated drops there were 326 rollbacks including 59 inside Sanctuary, deepest 7 frames. Rechecked verify_portal on both replay streams. The split preserved four Hearts. Agreement, undo and departure spent one Heart. Both seats began the second fight at 0% and 8% with three Hearts left.
- python3 tools/next.py, git diff --check and git diff --cached --check passed. No upload, public matchmaking, profile or system changes.
