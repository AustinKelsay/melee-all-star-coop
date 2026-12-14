# Start on Doubles and choose a campaign from Rules

Status: resolved
Blocked by: none

## Acceptance checks

Start live campaigns on native Doubles, retain explicit Grid and Solo Direct, and honor the selected partner. Browse the four presets and three Rules pages with either input device. Apply changes locally across both seats, keep online review read-only, and isolate Classic career credit. Check button glyphs and Rules bounds at both aspect ratios.

## Comments

The initial launcher test failed because a missing roster selected Grid. Live local campaigns now default to native Doubles, and hosts negotiate the roster with guests. Unsupported Pro partners retain their fighter and use CPU level 7. The launcher explains this fallback. Local preset identity and inactive encounter choices survive reselect without changing the invitation format. Classic invitations carry rules but no UI tab. Review infers Doubles from Competitive stages with Doubles goals and shows other Classic combinations under All-Star. It never replaces the invited settings.

The controller fixture first exposed a stale shared start flag when reusing the same seats file. Each independent run now gets a fresh file. Verified exit 85 in both directions across the Classic career boundary, including the resolved seed and applied settings. The existing records tests reject Adventure and Roguelike registration. Leaving Classic resets the local picks through the fresh room. Switching between Adventure and Roguelike can stay in the current room.

### Verification

- `make test` passed the C++ and rehearsal checks. System Python ran 211 tests with five dependency skips.
- `make test-pads` passed virtual controllers, native review, Ready locks, held-input guards, hidden-seat agreement, both relaunch directions, and ImGui geometry at 960×720 and 1280×720.
- `make test-desktop-pads` passed on the private virtual display.
- `make test-classic-room` passed the paired simulations, including branching campaigns and mismatch checks.
- `PYTHONPATH=tools .local/remote-env/bin/python -m unittest discover -s tests` passed all 211 tests with no skips, including the two-peer loopback launcher.
- The following syntax check passed against the pinned upstream checkout.

```sh
port=.local/upstream/port
g++ -std=c++17 -fsyntax-only -DMELEE_LINUX -Itools/arena -Isrc -I$port/third_party/imgui -I$port/runtime/ppc -I$port/runtime/host -I$port/linux/compat -include $port/linux/compat/windows.h $(pkg-config --cflags sdl2) tools/arena/draw.cpp tools/arena/play.cpp tools/arena/probe.cpp
```

- `bash -n tools/arena/play.sh`, `node --check` on the inline launcher script, `python3 tools/next.py` and `git diff --check` passed.
- Inspected a software rendering of all three native Rules pages and the Solo prompt with the game heading font. The ordinary keyboard window fixtures now follow the new page order. No full host or portable rebuild, in-game window run, physical controller session, Wine run or two-machine test was performed.

### Changed files

- [Makefile](../../../Makefile)
- [README.md](../../../README.md)
- [docs/play.md](../../../docs/play.md)
- [src/setup.hpp](../../../src/setup.hpp)
- [tests/controllers.cpp](../../../tests/controllers.cpp)
- [tests/desktop.cpp](../../../tests/desktop.cpp)
- [tests/roster_prompt.cpp](../../../tests/roster_prompt.cpp)
- [tests/setup.cpp](../../../tests/setup.cpp)
- [tests/test_classic_launch.py](../../../tests/test_classic_launch.py)
- [tests/test_full_classic.py](../../../tests/test_full_classic.py)
- [tests/test_launcher.py](../../../tests/test_launcher.py)
- [tests/test_windows.py](../../../tests/test_windows.py)
- [tools/arena/canvas.hpp](../../../tools/arena/canvas.hpp)
- [tools/arena/draw.cpp](../../../tools/arena/draw.cpp)
- [tools/arena/play.cpp](../../../tools/arena/play.cpp)
- [tools/arena/play.sh](../../../tools/arena/play.sh)
- [tools/arena/results.hpp](../../../tools/arena/results.hpp)
- [tools/arena/roster_prompt.hpp](../../../tools/arena/roster_prompt.hpp)
- [tools/arena/rules_text.hpp](../../../tools/arena/rules_text.hpp)
- [tools/arena/select.hpp](../../../tools/arena/select.hpp)
- [tools/arena/view.hpp](../../../tools/arena/view.hpp)
- [tools/arena_window.py](../../../tools/arena_window.py)
- [tools/desktop/menu.cpp](../../../tools/desktop/menu.cpp)
- [tools/desktop/menu.hpp](../../../tools/desktop/menu.hpp)
- [tools/journey_window.py](../../../tools/journey_window.py)
- [tools/launcher/modes.py](../../../tools/launcher/modes.py)
- [tools/launcher/session.py](../../../tools/launcher/session.py)
- [tools/launcher/ui/index.html](../../../tools/launcher/ui/index.html)
- [tools/native/play.py](../../../tools/native/play.py)
- [tests/canvas.cpp](../../../tests/canvas.cpp)
- This verification ticket.
