# Recognize your last victory in Sanctuary

Status: resolved
Blocked by: 01

## Player outcome
See the actual defeated rivals, find the Heart and understand what the portal will do. Inspect each Roguelike bonus from the room guide. Keep the same votes and rewards.

## Acceptance checks
Check Solo and doubles including the third enemy, narrow and wide displays, an earned Heart, split and undo. Keep hidden opponents off the display.

## Comments
- `make test-hud` reproduced Solo's shared label and missing defeated roster. The updated suite passed 3,160 frames across six resolutions. It checks one to three rivals, hidden encounters, split votes, an empty supply, undo, and every bonus in both directions. `build/test-guide` checks ownership, release and held directions.
- `LAST_HEART_RECORDS_ROOT=... COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 SANCTUARY=walk python3 tools/arena_window.py practice` passed on two private Linux seats. Reviewed the earned Heart and offer on wide and compact screens. Enlarged the latest medals on the wide shelf after this capture. The inspection control was tested offline.
- Hearts use the reversible campaign pickup with in-game damage feedback. The new shelf uses the installed fighter icons. The stage's decorative statues and shop timing are unchanged.
