# Local two-client campaign test

The [private host patch](../tools/arena/host.patch) uses one Linux computer and two headless game processes. It runs real fights inside a loopback-only Bubblewrap namespace. Each client uses a temporary profile and the same read-only release and disc. No sign-in, display or adapter is needed. All test files are under the ignored `.local/` directory.

## Run on the prepared machine

From the repo root, point `disc` at your clean NTSC 1.02 image. Build once or after a source change.

```bash
disc='/absolute/path/to/disc.iso'
tools/arena/build.sh
tools/arena/test.sh "$disc" save
```

For all scenarios, run the following from the same shell.

```bash
(for scenario in fixture reverse mismatch save heal-a heal-b victory; do
    tools/arena/test.sh "$disc" "$scenario" || exit 1
done)
```

Each invocation starts a fresh private room. Within that room the second Encounter changes both opponents. The release's ordinary Arena smoke test remains available [separately](arena-check.md).

| Scenario | First result | What the second fight demonstrates |
| --- | --- | --- |
| `fixture` | Substitute a known win at 37% and 81% after the fight | Both clients start at 37% and 81% |
| `reverse` | Same synthetic win with logical identities reversed | Port order reads 81% and 37% |
| `mismatch` | Same synthetic win, add 1% to one client's setup | Both detect the difference and cancel before a second match starts |
| `save` | Actual win with both CPUs starting at 300% | Retain the Heart and carry both players' damage |
| `heal-a`, `heal-b` | Same assisted fight with a scripted vote | Spend one Heart and reset only the chosen player |
| `victory` | Actual assisted win, save the Heart | A second assisted fight with both new CPUs at 300% must end in a team win |

The 300% handicap makes a scripted win practical. The second pair normally starts at 0%. Stage IDs are fixed at 28 and 8, except in `victory`, which uses stage 28 twice. These are test conditions. They say nothing about the difficulty of a fair fight.

## Evidence

The [checker](../tools/arena_replay.py) compares the clients' teams, stages, seeds, game IDs, outcomes, reported frame counts and the leading fighter in each port across both replay files. For rollback it keeps the last observation of a player on each frame. It verifies the campaign ending against the final stocks. It checks one stock and damage on the earliest frame, before control, including the negative countdown frames. Recheck an existing session with `python3 tools/arena_replay.py .local/arena/run.NAME save` using the printed folder and actual scenario.

For a mismatch, one peer may disconnect before the other's refusal timer expires. Both clients must detect mismatched settings and cancel. At least one must log the explicit setup refusal. Neither may record a second fight.

If the scripted team loses the opener, a process times out, or evidence is missing, the transition is unverified. Inspect each client's `output` in the printed folder. Keep raw client logs and replays local.

## Rebuild elsewhere

1. Prepare the [pinned release](arena-check.md#repeat-the-linux-smoke-test). Use Linux x86-64 with AVX2, Bash, Git, Python 3, a C++17 toolchain, CMake 3.25+, Ninja, pkg-config and Bubblewrap. Host dependencies include SDL2, OpenGL, GLEW, X11, libusb, OpenSSL, curl, FFmpeg, glslangValidator and spirv-cross.
2. Run `tools/arena/build.sh`. It checks out the pinned source under `.local/upstream/` if absent, checks the commit, applies the test patch and builds only the host. Header declarations come from upstream's symbol map. No game data is generated or committed. The helper also searches `.local/env/bin` for tools and `.local/deps/usr` for libraries.
3. Use the test script above. Its filesystem mounts assume an Arch-style Linux layout. The compiled probe is for isolated test rooms only. Keep the ordinary release intact for the [two-computer check](arena-check.md#remote-test).
