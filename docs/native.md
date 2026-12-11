# Native rollback playtest

Each computer runs its own copy of the campaign. You see and hear your own game. The private WebRTC connection carries Arena messages and rollback input packets. The engine uses its usual two frames of local input delay and predicts late remote inputs. A bad connection can still cause corrections or stalls. Each player waits for matching confirmed results before moving on.

## Connect two computers

Use the same campaign revision, the pinned Melee Unlocked 1.0.70 release for your platform and your own NTSC 1.02 disc image. Close Dolphin so the adapter is free. Use the first occupied GameCube adapter port on each computer or use the P1 keyboard controls on both. This mode is independent of public Slippi matchmaking.

On a [prepared Linux checkout](play.md#setup), run `tools/arena/build.sh` after updating. Set `MELEE_DISC` or use `.local/disc.iso`. The first launch uses uv to prepare the Python environment.

1. P1 runs `make native-host`. Use `make native-host PRACTICE=1` for automated combat with manual menus and votes.
2. P2 runs `make native-join` on Linux.
3. Send the whole HOST line privately. P2 pastes it, presses Enter and sends back the JOIN line. P1 pastes the reply and presses Enter. Keep codes private, including screenshots. They contain connection addresses and session credentials. Exchange them with a trusted friend.
4. Both windows should open. Check the HOST or GUEST label and controller port. Pick with the stick or A/D. Toggle Clean Sweep with X or H. Confirm with the A button or F. Ready is final. [Fight, vote and retry](play.md#play-a-run) as teammates.
5. Closing either game ends the session. If interrupted, start again with fresh codes. Each client prints its own log and replay directory. To compare a fight, run `python3 tools/arena_friend.py results first.slp second.slp` on two copies of the same encounter and compare the signatures.

By default both launchers use Google STUN to discover addresses. On a shared LAN or private VPN add `LAN=1` on the host to skip STUN. The guest inherits the mode. There is no relay if a direct route fails. Neither launcher changes firewall or router settings. The [streaming option](remote.md) still works as a separate mode.

## Reproduce the Linux checks

Run `make native-check` for two practice fights, a split vote, heal and retry. Use `make native-live-check` to drive each window in turn during an unassisted fight. Both need the [window test dependencies](play.md), iproute2, util-linux and a kernel supporting user namespaces and netem. The tests exchange real one-use codes without STUN. Only the transport runs in the impaired test network. Each game gets its own loopback namespace and disposable profile. Test logs stay in `.local/arena`. Both tests require matching recordings, observed rollback, measured packet loss, matching scores and confirmed results. They cannot establish physical controller latency or Internet reachability.
