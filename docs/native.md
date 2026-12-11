# Native rollback playtest

Each computer runs its own copy of the campaign. You see and hear your own game. The private WebRTC connection carries Arena messages and rollback input packets. The engine uses its usual two frames of local input delay and predicts late remote inputs. A bad connection can still cause corrections or stalls. Each player waits for matching confirmed results before moving on.

## Prepare the Windows guest

Send **`dist/Last-Heart-Windows.zip`** to the Windows player. Use the portable ZIP with `Join.cmd` at the top level. The older source kit with `Setup.cmd` is for developers.

1. Extract the entire ZIP into a new short folder such as `C:\Games\LastHeart`. Use Windows x64 with AVX2 and a compatible GPU. This is an unsigned private test build.
2. Close Dolphin and plug in one controller. Drag your own clean NTSC 1.02 ISO onto `Join.cmd`.
3. The first run fetches the stock Windows release from GitHub (about 175 MB), checks its SHA-256 and prepares a private game directory. Wait for the HOST prompt. No admin installation, development tools or Slippi login are required.

The ZIP bundles a custom host, embedded Python and Windows dependencies. The original disc and stock game files stay out of the bundle. To pre-stage a download, place the original [Windows release ZIP](https://github.com/Hero88go/melee-unlocked/releases/download/v1.0.70/MeleeUnlocked-1.0.70-win64.zip) at `App\.local\arena\windows.zip` before launching. It gets the same check. Use a new extraction for each build. Remove the folder to uninstall.

## Connect two computers

Use the same campaign revision, the pinned Melee Unlocked 1.0.70 release for your platform and your own NTSC 1.02 disc image. Close Dolphin so the adapter is free. Use the first occupied GameCube adapter port on each computer or use the P1 keyboard controls on both. This mode is independent of public Slippi matchmaking.

On a [prepared Linux checkout](play.md#setup), run `tools/arena/build.sh` after updating. Set `MELEE_DISC` or use `.local/disc.iso`. The first launch uses uv to prepare the Python environment.

1. P1 runs `make native-host`. Use `make native-host PRACTICE=1` for automated combat with manual menus and votes.
2. P2 uses the Windows steps above or runs `make native-join` on Linux.
3. Send the whole HOST line privately. P2 pastes it, presses Enter and sends back the JOIN line. P1 pastes the reply and presses Enter. Keep codes private, including screenshots. They contain connection addresses and session credentials. Exchange them with a trusted friend.
4. Both windows should open. Check the HOST or GUEST label and controller port. Pick with the stick or A/D. Toggle Clean Sweep with X or H. Confirm with the A button or F. Ready is final. [Fight, vote and retry](play.md#play-a-run) as teammates.
5. Closing either game ends the session. If interrupted, start again with fresh codes. Each client prints its own log and replay directory. Compare the short codes in the terminals after leaving. The code hashes recorded fighter states for that encounter. Ping, rollbacks and stalls can differ between players. A missing or different code means the match needs investigation. Keep logs local.

By default both launchers use Google STUN to discover addresses. On a shared LAN or private VPN add `LAN=1` on the host to skip STUN. The guest inherits the mode. There is no relay if a direct route fails. Neither launcher changes firewall or router settings. The [streaming option](remote.md) still works as a separate mode.

## Reproduce the Linux checks

Run `make native-check` for two practice fights, a split vote, heal and retry. Use `make native-live-check` to drive each window in turn during an unassisted fight. Both need the [window test dependencies](play.md), iproute2, util-linux and a kernel supporting user namespaces and netem. The tests exchange real one-use codes without STUN. Only the transport runs in the impaired test network. Each game gets its own loopback namespace and disposable profile. Test logs stay in `.local/arena`. Both tests require matching recordings, observed rollback, measured packet loss, matching scores and confirmed results. They cannot establish physical controller latency or Internet reachability.

To exercise the late attack on retry, run `COOP_LATE_RETRY=1 make native-check` or `COOP_LATE_RETRY=1 tools/native/wine.sh native`. The test pauses delivery of P2’s game packets for 800 ms after online frame 329 on the retry. It requires a rollback across the knockout and the correct P2 attack on replay frames 207–211. If packet loss or timing prevents the trigger, the test reports that it missed the intended condition.

## What has been verified

Two Linux clients on one computer exchanged private invites, recorded independent live movement and completed a separate practice Run through a split vote, healing and retry. Their recordings agreed with simulated loss and roughly 80 ms round-trip delay. The Windows executable also ran under Wine against Linux. A live test recorded independent movement and matching fight codes with 80–85 ms median ping. Software rendering produced stalls, so these tests do not establish how responsive it feels with two people.

An earlier build could save a predicted knockout before the last remote input arrived. The paired recorder now waits for the stable game report and replaces rolled-back frames before scoring and saving. This does not change input delay. Use a fresh extraction of the current ZIP on Windows. See the [replay regression test](../.scratch/native/issues/06-replay-tail.md).

## Build the portable ZIP on Linux

The prepared checkout uses xwin 0.10.0 with the x64 Windows SDK 10.0.26100 and MSVC 14.44 headers and libraries. Supply a locally provisioned SDK via `XWIN_SDK` or run `xwin splat --output .local/portable/sdk` and review the Microsoft terms when prompted. Provide clang-cl, llvm-lib, llvm-rc, llvm-mt, lld-link (or the Rust LLVM linker), CMake, Ninja, Git, uv, Python 3.11 and the original Windows archive at `.local/arena/windows.zip`.

Run `make native-portable`. The build uses a separate pinned checkout, skips the static translator unused by the source host, reuses the verified release's four unchanged DXIL shaders and cross-links an x64 application with the MSVC ABI. It fetches the digest-checked Python 3.11.9 embeddable distribution and installs pinned Windows wheels into the archive. Rebuild the Linux host after any shared code changes. `make native-kit` still generates a source-only alternative for building directly with Visual Studio 2022.

## Check the actual ZIP under Wine

`tools/native/wine.sh native-live` drives the packaged Windows guest alongside a Linux host. `tools/native/wine.sh native` exercises Rest and retry. Both use the same disposable X server, private network and verified local copy of the release ZIP. The Wine prefix lives under `.local/portable/wine-data`. These optional development tests expect Proton Experimental's files directory (override with `PROTON_ROOT`) and an extracted matching Arch vulkan-swrast package under `.local/portable/mesa`. The simulated link adds 20 ms to each of four loopback traversals per round trip, including the Windows relay. Neither the real Internet nor an actual Windows PC, audio device or adapter is exercised. See the [two-player check](../.scratch/native/issues/04-live.md).
