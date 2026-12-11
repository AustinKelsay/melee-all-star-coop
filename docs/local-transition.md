# Local two-client campaign test

For interactive controls, see [local play](play.md). This automated test of the [private host patch](../tools/arena/host.patch) uses one Linux computer and two headless game processes. It runs real fights inside a loopback-only Bubblewrap namespace. Each client uses a temporary profile and the same read-only release and disc. No sign-in, display or adapter is needed. All test files are under the ignored `.local/` directory.

## Run on the prepared machine

From the repo root, point `disc` at your clean NTSC 1.02 image. Build once or after a source change.

```bash
disc='/absolute/path/to/disc.iso'
tools/arena/build.sh
tools/arena/test.sh "$disc" duo
```

For all scenarios, run the following from the same shell.

```bash
(for scenario in duo swap silent drop fixture reverse mismatch save heal-a heal-b victory; do
    tools/arena/test.sh "$disc" "$scenario" || exit 1
done)
```

Each invocation starts a fresh private room. When a second Encounter starts, both opponents change in that room. The release's ordinary Arena smoke test remains available [separately](arena-check.md).

| Scenario | First result | What the second fight demonstrates |
| --- | --- | --- |
| `duo` | A hosts, B joins | Vote separately, disagree, then heal A |
| `swap` | B hosts, A joins | Switch ports and repeat while keeping fighters, controls and healing attached to each player |
| `silent` | B withholds their vote | Both clients wait without spending the Heart or starting fight two |
| `drop` | B exits while A waits | The host interrupts the Run with the Heart intact |
| `fixture` | Substitute a known win at 37% and 81% after the fight | Both clients start at 37% and 81% |
| `reverse` | Same synthetic win with logical identities reversed | Port order reads 81% and 37% |
| `mismatch` | Same synthetic win, add 1% to one client's setup | Both detect the difference and cancel before a second match starts |
| `save` | Actual win with both CPUs starting at 300% | Retain the Heart and carry both players' damage |
| `heal-a`, `heal-b` | Same assisted fight with a scripted vote | Spend one Heart and reset only the chosen player |
| `victory` | Actual assisted win, save the Heart | A second assisted fight with both new CPUs at 300% must end in a team win |

The 300% handicap makes a scripted win practical. The second pair normally starts at 0%. Stage IDs are fixed at 28 and 8, except in `victory`, which uses stage 28 twice. These are test conditions. They say nothing about the difficulty of a fair fight.

## Two-player checks

Run `duo` and `swap` for two independent player scripts. These launch two instances of the same private host build. A and B keep their own profiles, fighters and input patterns as the room host changes between tests. In both cases the host sets up the first CPU pair at 300%. After a confirmed win, each client changes its own CPU through the Arena action used by the menu. The guest sends the action to the host over the room link.

The clients exchange scripted votes over that link. A votes Save. B waits 60 room ticks and votes Heal A. Both must see one Heart left and a new ballot. They then agree on Heal A. The checker verifies the sender and recipient for each vote. This headless scenario runs one campaign with two scripted ballots. The playable window supports repeated ballots and retries.

The two clients record C-stick input on each port. After rollback the checker requires both replays to agree on confirmed vertical C-stick values from frame zero onward. Only explicitly unconfirmed predictions in the final rollback window are exempt. A holds each direction for five frames, B for eight. The checker uses the median over five cycles because a stall can extend a pulse. A menu input can differ on countdown frame −123. The post-frame comparison includes the entire countdown and requires both clients to agree on fighter states throughout.

For `silent` and `drop`, both clients must still be waiting after 180 room ticks with no second setup. In `drop`, the guest process ends early. The host must observe the departure and interrupt the Run. Closing the test processes ends the experiment. This does not test reconnecting.

## Simulated network

Use the same disc and built host, plus Linux netem, iproute2 with JSON statistics and seed support, and util-linux `setpriv`. From the repo root, run both host orders at each setting.

```bash
(for profile in regional rough; do
    for scenario in duo swap; do
        tools/arena/test.sh "$disc" "$scenario" "$profile" || exit 1
    done
done)
```

The optional third argument defaults to the fast `local` test. For network simulation the game runs at normal speed. The [network helper](../tools/arena_network.py) applies delay and loss to traffic in both directions on the private loopback interface, including the room link, input exchange and voting. It drops all capabilities before either client launches. Exiting Bubblewrap destroys the namespace and its queue. No host network setup or sudo is needed.

| Profile | Delay each way | Jitter each way | Random loss per packet |
| --- | --- | --- | --- |
| `regional` | 20 ms | ±3 ms | 0.5% |
| `rough` | 40 ms | ±8 ms | 1% |

The seed is 42. Scheduling and packet counts can vary. The checker verifies queue settings and counters before and after the session, requires actual packet drops and checks the median ping reported by each client in each match. Drop counts cover the full session, including menus. Recheck an existing run with `python3 tools/arena_replay.py .local/arena/run.NAME duo rough` using its scenario and profile.

These tests cover simulated network conditions on one computer. [Two players on separate machines](arena-check.md#remote-test) still need to check remote pairing and how the game feels.

## Evidence

The [checker](../tools/arena_replay.py) compares the clients' teams, stages, seeds, game IDs, outcomes, reported frame counts and the leading fighter in each port across both replay files. For rollback it keeps the last observation of a player on each frame. It verifies the campaign ending against the final stocks. It checks one stock and damage on the earliest frame, before control, including the negative countdown frames. Recheck an existing session with `python3 tools/arena_replay.py .local/arena/run.NAME save` using the printed folder and actual scenario.

For a mismatch, one peer may disconnect before the other's refusal timer expires. Both clients must detect mismatched settings and cancel. At least one must log the explicit setup refusal. Neither may record a second fight.

If the scripted team loses the opener, a process times out, or evidence is missing, the transition is unverified. Inspect each client's `output` in the printed folder. Keep raw client logs and replays local.

## Rebuild elsewhere

1. Prepare the [pinned release](arena-check.md#repeat-the-linux-smoke-test). Use Linux x86-64 with AVX2, Bash, Git, Python 3, a C++17 toolchain, CMake 3.25+, Ninja, pkg-config and Bubblewrap. Host dependencies include SDL2, OpenGL, GLEW, X11, libusb, OpenSSL, curl, FFmpeg, glslangValidator and spirv-cross.
2. Run `tools/arena/build.sh`. It checks out the pinned source under `.local/upstream/` if absent, checks the commit, applies the test patch and builds only the host. Header declarations come from upstream's symbol map. No game data is generated or committed. The helper also searches `.local/env/bin` for tools and `.local/deps/usr` for libraries.
3. Use the test script above. Its filesystem mounts assume an Arch-style Linux layout. The compiled probe is for isolated test rooms only. Keep the ordinary release intact for the [two-computer check](arena-check.md#remote-test).
