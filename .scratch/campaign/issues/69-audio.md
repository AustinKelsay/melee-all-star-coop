# Keep hidden menu sounds out of Solo

Status: resolved

Blocked by: none

## Acceptance checks

While Classic sits at fighter select, automatic navigation of the underlying menus must produce no game effects. Keep the music, Classic feedback and real match sounds. Check the Easy Solo route on an isolated display with an audio capture. Preserve the matching Linux and Windows builds.

## Comments

- The owner heard menu sounds without pressing anything on the first route. The visible process runs a scripted path through character select behind the lobby. Its hidden partner already uses a dummy device at zero volume.
- `python3 tools/arena_window.py audio` failed on the previous build (.local/arena/play.goxtRK). Before any player input the effects track contained bursts at the times of the scripted menu moves. The visible seat now uses the host's game effects mute outside the match scene. Both fights and the playable Sanctuary use that scene. Music and Classic cues mix separately. No system audio configuration changed.
- `tools/arena/build.sh`, `UV_OFFLINE=1 make native-portable` and `UV_OFFLINE=1 make native-preflight` passed with build 80e485913f8067db5e4bd592. The previous pair remains available as 7d572911. The first controller and room test builds lacked an audio stub. Added mute assertions to both fixtures and reran `make -j3 test test-classic-room test-pads` successfully, including 82 Python tests, virtual pads, the walkable room and paired menus.
- The same Solo check passed with the patched build (.local/arena/play.hOEVUn). Extended the check to capture the final mix too. A fresh run (.local/arena/play.2Lltbw) passed with music in the idle lobby, no effects through frame 900, and nonzero game effects in fight one. The harness closed the test game after the check. This verified Linux output before the physical device. Windows audio and the owner's speakers were not tested.
