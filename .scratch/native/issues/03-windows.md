# Prepare the independent Windows player

Status: resolved

Blocked by: 02

## Acceptance checks

Make native input and campaign code portable. Prepare a reproducible Windows host build and private join flow. Distinguish cross-compilation checks from an actual Windows run.

## Comments

- `make native-windows-check` passed. The extracted kit verified the original archive, applied the patch in a fresh checkout and generated a Windows CMake graph including all four campaign sources. Ninja dry-run passed. The first cross-compile failed on Linux-only shared memory headers. After separating platform paths, Zig compiled all four sources against Windows x64 headers into COFF objects. A uv dry run resolved Windows x64 Python 3.11 wheels for the kit.
- `make test test-pads` passed with 24 Python tests plus C++ checks. Covered clean extraction and stamp compatibility, guest startup arguments, separate profiles, simulated adapter port four and refusing to print a signature for an unconfirmed match. `python3 tools/arena_window.py play` passed the couch regression with 135 frames of simultaneous movement.
- `make native-live-check` passed after adding post-game signatures. Two Linux games moved independently and printed matching fight codes at 78 ms median ping. There were 139 packet drops and 24 corrections up to seven frames, with zero reported desyncs.
- No MSVC, Windows SDK or Windows game process ran here. The source kit requires Visual Studio 2022 Build Tools, Git and Python on Windows. Physical adapters, real audio, STUN and Internet play remain open in ticket 04.
- Final `make native-check` passed at 78–80 ms median ping, 208 dropped packets, 209 corrections up to seven frames, no reported desyncs and matching terminal codes for every encounter through retry. The busiest client logged 100 stalls in fight two.
- `node tests/adapter.cjs` and `PYTHONPATH=tools .local/remote-env/bin/python -m remote.check --adapter` passed the streaming fallback including simulated guest disconnect and shutdown.
