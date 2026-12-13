# Keep fullscreen from the launcher through character reselect

Status: resolved
Blocked by: 79

## Acceptance checks

Give the local menu a visible fullscreen toggle. Preserve the mode, route and roster. Holding the button changes the display once. A fullscreen launch opens the visible local seat fullscreen and keeps it on re-entry. A fresh windowed launch still starts windowed. No desktop settings or remote seat changes.

## Comments

The first desktop playtest needed separate fullscreen actions on the menu and game. The game opened at 1152×648. Its existing Linux host supports a fullscreen argument.

The menu offers X, F11 and a clickable fullscreen action. It also recognizes a menu covering its whole display at launch. Only the visible local game receives the existing fullscreen option. Re-entry inherits the launch choice. Fresh shortcuts start windowed.

- Before implementation the desktop dispatch test rejected the fullscreen selection. `make -j2 test test-desktop-pads` now passes, including 88 Python tests and a held X on simulated adapter port 4.
- `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_TEST_DESKTOP=1 COOP_TEST_FULLSCREEN=1 COOP_CAPTURE=1 python3 tools/arena_window.py reselect` passed. Xvfb alone did not apply fullscreen requests. The test now runs xfwm4 with a private D-Bus and temporary home inside Bubblewrap on that Xvfb display. The launcher, Solo roster and fresh roster were each 1280×720. The new fight started with the new fighter and original partner.
- With `COOP_TEST_FULLSCREEN=0` and `play`, the launcher stayed 960×580 and the couch roster 1152×648. Both replays matched and showed 141 frames of opposite directions. A separate mouse and F11 test went from 960×580 to 2560×1440 and back, then cancelled.
- The owner’s actual Wayland desktop, physical controller and remote clients were not used to test this change.
