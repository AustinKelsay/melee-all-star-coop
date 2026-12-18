# Make the roster rules easy to read on a TV

Status: resolved
Blocked by: none

## Acceptance checks

Show a single short list, focused help and correct paging on native and fallback menus. Keep all rules reachable. Show accurate practice, partner and campaign information. Verify controller, keyboard and read-only paths at every HUD resolution.

## Comments

Reproduced the overloaded page and the incorrect full-run description for a practice launch in tests/hud.cpp and tests/setup.cpp. The current screen follows the stick in a four-row list and shows the selected effect beside it. Passed make test-hud (2,230 frames at six sizes), build/test-setup and build/test-roster-prompt. Inspected offscreen renders of the preview and practice pages. Physical readability still needs player feedback.
