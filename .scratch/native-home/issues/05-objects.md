# Bring the Heart and rival display onto the stage

Status: resolved
Blocked by: 04

## Player outcome
Collect a dimensional Heart and see the defeated roster in the room. Keep the game disc and progression intact.

## Acceptance checks
Exercise pickup, undo, both layouts, fog and a recorded room. Document engine limits.

## Comments
- Added projection and Heart reversal tests in test-ground and test-portal, plus defeated-only, deduplicated gallery coverage in test-hud. Passed these and test-fighter-art, including 3,160 overlay frames at six resolutions.
- Ran `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_TEST_HEAL_UNDO=1 SANCTUARY=walk python3 tools/arena_window.py practice` with private records. Both models loaded on the installed Linux host. Checked the wide and narrow views and the vote, undo, re-agreement and exit sequence. Raised the bases slightly to clear the stock display.
- The pinned build lacks a reversible item API across hosts. The Heart is a rotating 3D mesh at the existing campaign pickup, with the spend committed at the portal. Full-body trophy views come from the installed model renderer and follow the stage camera. These are presentation layers, not engine entities. The original decorative statues remain.
- Repeated the installed-host rehearsal on the final build. Verified both views clear the stock count, both full-body models loaded, undo returned the Heart and the next fight started.
