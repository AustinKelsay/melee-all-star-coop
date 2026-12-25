# Native Sanctuary objects

Status: resolved
Blocked by: 06

## Player outcome
Show real Heart Container items and the actual defeated roster on the room's original trophy stands. Preserve the shared Heart rule.

## Acceptance checks
Rebuild the private library from pinned sources, check the installed stage, agreement, undo, exit and fallback. Keep incompatible simulations apart.

## Comments
- The pinned port source supplied the missing stage hooks. Prepared its pinned submodule in a separate build tree. Fixed one stale replay-tag context and the upstream AX header path. Rebuilt from a clean dependency checkout with GCC 16 and locally extracted MinGW-w64 GCC 16. Original release libraries, disc and profiles are unchanged.
- The stage creates real item-kind 8 objects and attaches defeated models through the native trophy routine. The first visual check found edge-on items and hidden trophies. Adjusted the model rotation and scale, then filled the front row from the tree. Vanilla pickups and expiration are disabled for these stations. Confirmed votes drive the visual state. Only the portal commits inventory and damage.
- Ran the Linux practice window with scripted inputs, undo and wide and narrow captures. Repeated with COOP_STAGE_OBJECTS=0 and verified the fallback. The Linux and Windows builds have distinct compatibility stamps from stock clients. Sources and build details are in docs/adr/0006-sanctuary-objects.md.
- Added item-event checks to the replay reader and verified the first Linux/Wine rehearsal on both seats. The replays showed exactly the two station positions during each visit and no Heart Containers in either fight. The original run passed 59 Sanctuary rollbacks, depth 7. No external connections, physical controllers, live audio or real Windows machine were tested.
- Final build 3cce7963f7119cf948ef860f passed make engine-rooms, make native-portable, native-preflight and make test including 331 Python tests. Also passed test-classic-room and test-pads. A later repack changed only the Python replay reader. The paired game binaries were unchanged.
- Final COOP_TEST_OBJECTS=1 COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native passed with 248 simulated drops and 323 rollbacks, including 56 in Sanctuary to depth 7. Checked both final replay streams with verify_portal, including item events, split, undo and one spend on exit. The next fight began at 0% and 8% with three Hearts.
