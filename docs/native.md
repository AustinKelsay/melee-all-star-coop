# Native rollback playtest

Each computer runs its own copy of the campaign. You see and hear your own game. The private WebRTC connection carries Arena messages and rollback input packets. The engine uses its usual two frames of local input delay and predicts late remote inputs. A bad connection can still cause corrections or stalls. Each player waits for matching confirmed results before moving on.

## Classic quick start

For a first game, use the [short play guide](quick-start.txt). On the prepared Linux host, run `make native-classic LENGTH=7 DIFFICULTY=easy SEED=33811`. The Windows guest extracts the current `dist/Last-Heart-Windows.zip` into a fresh folder and drops their ISO onto `Join.cmd`. Exchange the full HOST and JOIN lines privately. Check for **7 fights**, **Easy**, **2 Hearts** and **Stand Together** before locking in. Both clients need the same campaign revision.

For [Adventure or Roguelike](play.md#branching-campaigns), use `make native-classic ROUTE=first MODE=adventure` or `make native-classic ROUTE=boss MODE=roguelike`. The invitation sets the campaign for both players. Each player moves and confirms on their own controller. The Windows guest uses **A/D** and **F** on keyboard. Hold **Q** for the guide during a choice. Use the same build on both computers.

The HOST line carries the [Classic settings](play.md#run-settings). For the featured route from the Solo recording, use `make native-classic ROUTE=boss`. Look for **Fast Friends** in the opener. This command gives both players control and normal opponent damage.

For [trained rivals](pro-ai.md), check the Linux files with `make pro-ai-check` and use `make native-classic ROUTE=first AI=adaptive`. The guest uses the matching Windows ZIP and the models in their original Arena release. Both players keep their own seats. A trained Solo partner is available only in local Solo play.

To face the **Boss Duo**, host with `make native-classic LENGTH=7 DIFFICULTY=easy SEED=33811 FINALE=boss`. The guest gets the same finale automatically. Each teammate has one stock against two rivals with two stocks apiece. Use the lobby route map to confirm the choice before Ready.

For four attack goals, host with `make native-classic GOALS=doubles SEED=33811`. Your guest joins with the invitation as usual. Check for **Doubles** and **One-Two** before readying up. Both computers need the matching build.

For a short game with changing AI and occasional items, host with `make native-classic LENGTH=7 DIFFICULTY=easy STAGES=home AI=progressive ITEMS=curated LINEUP=themed GOALS=teamwork FINALE=encore`. Check the rule line in both lobbies. P1 can review confirmed results with `make records` after the session.

**To try a bonus fight immediately**, P1 can run `make native-classic SEED=33811`. Both players should see **Stand Together** above the fighter cards. If you win with both players alive, you should have four Hearts at the first vote. See [fight challenge rules](play.md#fight-challenges).

## Offline playtest guide

On the prepared host, open `dist/Classic-Showcase/Open-Classic.html` for the current tour, four recordings and 14 screenshots. The three-page guide is `dist/Classic-Showcase/Play-Classic.pdf`. To view on another device, extract `dist/Classic-Showcase.zip` first. Keep the gallery, recordings and screenshots together.

The short tour combines separate Solo setup, shared-screen practice and Encore rehearsal sessions. The combat uses scripted inputs and silent virtual displays. Opening practice opponents start at 300%. The team earns a Heart, splits a vote, heals P1 and survives to the third fight. The separate finale recording begins at fight seven to show both attempts. None of these sessions count toward a career.

To regenerate the PDF from the prepared local captures and game fonts, run `.local/guide/venv/bin/python tools/classic_guide.py` in the repo root. The guide uses ReportLab. The gallery and its source material stay out of Git.

Use the one-page `dist/Classic-Challenges.pdf` for the original goals or `dist/Teamwork-Challenges.pdf` for [Teamwork](play.md#fight-challenges). Open the Teamwork PDF’s Attachments panel for a silent 41-second Practice reel. If the viewer hides attachments, open `dist/Playable-Sanctuary/Teamwork/Teamwork-Highlights.mp4` directly. It shows clips from fights 5, 7 and 10 with 300% CPU starts. The card shows the Windows guest under Wine.

For Doubles, open `dist/Doubles-Challenges.pdf`. The fight numbers follow Standard seed 33811. Its attachment, `dist/Playable-Sanctuary/Doubles/Split-KOs.mp4`, shows the portal, fight five and the return to Rest. Practice gives the opponents 300% starting damage and leaves your career alone. The saved Double Act trophy requires a regular Run on the host.

For healing, team stats and replay controls, open `dist/Rest-to-Victory.pdf` or the smaller `dist/Rest-to-Victory-Lite.pdf` without the video. The paired screenshot shows the P1 heal with a Windows guest on Wine. The separate Solo Practice clip shows the last portal and the entire winning attempt. Both rivals start each fight at 300%. If your viewer hides attachments, play `dist/Playable-Sanctuary/First-Clear/First-Clear.mp4`. Rebuild from the private captures with `.local/guide/venv/bin/python tools/clear_guide.py`.

For the three finale rules and sky unlocks, open `dist/Classic-Finales.pdf`. The last room comes from the Windows guest running under Wine. The Trophy Room shows a disposable test career. The attached 47-second clip comes from a separate shared-screen Hard Practice Run with 300% enemy starts. The team loses both attempts. Open `dist/Playable-Sanctuary/Boss-Duo/Boss-Duo.mp4` directly if attachments are hidden. Rebuild from the private captures with `make build/rehearse` and `.local/guide/venv/bin/python tools/finale_guide.py`.

To rebuild the Teamwork card locally, run `make build/rehearse` and `.local/guide/venv/bin/python tools/teamwork_guide.py`. It checks the seeded goal preview and uses the prepared fonts, `Guest-Sanctuary.png` and the MP4 in the Teamwork folder. Add `--doubles` to build the Doubles card with `Second-Heart.png` and `Split-KOs.mp4` in the Doubles folder. Both commands use ffprobe to check the clip length. Keep the captures and PDFs local.

It also has an eight-page guide to the original two-fight rehearsal in `dist/The-Last-Heart-Guide.pdf`. Start on page 3 for setup or page 6 for live controls. Page 8 lists the three rehearsal clips. Save them from the PDF reader’s Attachments panel, or extract `dist/The-Last-Heart-Guide-and-Clips.zip` for a smaller PDF with separate MP4 files. These private local materials are separate from the Windows game package.

## Prepare the Windows guest

Send **`dist/Last-Heart-Windows.zip`** to the Windows player. Use the portable ZIP with `Join.cmd` at the top level. The older source kit with `Setup.cmd` is for developers.

1. Extract the entire ZIP into a new short folder such as `C:\Games\LastHeart`. Use Windows x64 with AVX2 and a compatible GPU. This is an unsigned private test build.
2. Close Dolphin and plug in one controller. Drag your own clean NTSC 1.02 ISO onto `Join.cmd`.
3. The first run fetches the stock Windows release from GitHub (about 175 MB), checks its SHA-256 and prepares a private game directory. Wait for the HOST prompt. No admin installation, development tools or Slippi login are required.

The ZIP bundles a custom host, embedded Python and Windows dependencies. Sanctuary builds also include the matching game library compiled from source and its rollback data. The original disc and stock game files stay out of the bundle. To pre-stage a download, place the original [Windows release ZIP](https://github.com/Hero88go/melee-unlocked/releases/download/v1.0.70/MeleeUnlocked-1.0.70-win64.zip) at `App\.local\arena\windows.zip` before launching. It gets the same check. Use a new extraction for each build. Remove the folder to uninstall.

## Check before pairing

On the prepared Linux host run `make native-preflight`. On Windows drag the ISO onto `Check.cmd`. This also prepares the first download. Each checks the local campaign revision, disc digest, required files and local UDP. An adapter marked visible means the operating system sees it. In the lobby, check for **GC PORT** and move the stick to light the input indicator. If the label stays on **KEYBOARD**, close Dolphin and reconnect the adapter before readying.

Normal startup repeats the checks automatically. After both invite codes match, each client sends a test packet through the private data channel and waits for its echo before opening the game. A local check alone cannot establish that two Internet connections can reach each other.

## Connect two computers

Use the same campaign revision, the pinned Melee Unlocked 1.0.70 release for your platform and your own NTSC 1.02 disc image. Close Dolphin so the adapter is free. Use the first occupied GameCube adapter port on each computer or use the P1 keyboard controls on both. This mode is independent of public Slippi matchmaking.

On a [prepared Linux checkout](play.md#setup), run `tools/arena/build.sh` after updating. Set `MELEE_DISC` or use `.local/disc.iso`. The first launch uses uv to prepare the Python environment.

Linux quick play shares one game process between the two local simulations. Joining an online room still starts an isolated client for your seat. Each computer needs a matching campaign build.

1. P1 runs `make native-classic` or `make native-host` for the two-fight rehearsal. Classic loads the [playable Sanctuary](play.md#sanctuary). Add `SANCTUARY=menu` to use the previous ballot. Add `PRACTICE=1` for automated fights and manual room controls.
2. P2 uses the Windows steps above or runs `make native-join` on Linux.
3. Send the whole HOST line privately. P2 pastes it, presses Enter and sends back the JOIN line. P1 pastes the reply and presses Enter. Keep codes private, including screenshots. They contain connection addresses and session credentials. Exchange them with a trusted friend.
4. Both windows should open. Check the HOST or GUEST label and controller port. Hold a shield trigger or R on either computer to [scout the route](play.md#classic). Release and move with the stick or WASD. P1 can change the team costumes with the C-stick or 1/2. Press X or H to request [Clean Sweep](play.md#optional-clean-sweep) or join your partner’s request. Both screens show ON when you agree. Press A or F to pick. B or G goes back. Confirm again to ready, or use Start for quick ready. Ready is final. [Fight, vote and retry](play.md#play-a-run) as teammates.
5. Closing either game ends the session. If interrupted, start again with fresh codes. Each client prints its own log and replay directory. Compare the short codes in the terminals after leaving. The code hashes recorded fighter states for that encounter. Ping, rollbacks and stalls can differ between players. A missing or different code means the match needs investigation. Keep logs local.

By default both launchers use Google STUN to discover addresses. On a shared LAN or private VPN add `LAN=1` on the host to skip STUN. The guest inherits the mode. There is no relay if a direct route fails. Neither launcher changes firewall or router settings. The [streaming option](remote.md) still works as a separate mode.

## Read the connection panel

During a native fight, **LIVE** shows current ping, number of rollbacks, deepest correction in frames and cumulative stalls. These reset each fight. A stall counts a skipped game tick and can include timing adjustments. The initial peer check measures just the data channel. In-game ping includes the game’s own packet route.

**SYNCING** waits for the first ping. **WAITING** appears after six consecutive ticks waiting for remote input. If **DESYNC** appears or the replay codes differ, save reports from both computers before trying another session.

## Save a report

On Windows double-click `Report.cmd` beside `Join.cmd`. On Linux run `make native-report` (add `GUEST=1` for a Linux guest). These generate `Last-Heart-Report.txt` by the Windows launcher or in Linux’s `dist/` folder. This works during play and after a failed check. Save it before starting another check or connection, which replaces the latest attempt.

The report lists each Sanctuary visit beside its own connection stats. Only combat has fight codes. Retries count as separate fights in both copies of the report.

Only share the generated text file. It includes build, setup step, controller status, mode, network counters and confirmed fight codes when available. The exporter omits addresses, invites, account names, paths, raw logs and replays. It does not upload anything.

## Use a previous build on the prepared host

Close both games first. Use the same revision on both computers and extract its Windows ZIP into a fresh directory. These backups are local to the prepared host.

| Classic fallback | Linux | Windows |
| --- | --- | --- |
| Before Heart pickups, with menu audio fix | `make -C .local/fallback-80e48591 native-classic` | `dist/Last-Heart-Windows-80e48591.zip` |
| Fight practice and Sanctuary prompts | `make -C .local/fallback-7d572911 native-classic` | `dist/Last-Heart-Windows-7d572911.zip` |
| Morning build with corrected guest guide | `make -C .local/fallback-20261212 native-classic` | `dist/Last-Heart-Windows-20261212.zip` |
| Boss Duo, team stats and confirmed scores | `make -C .local/fallback-9ffe9ff native-classic` | `dist/Last-Heart-Windows-9ffe9ff.zip` |
| Teamwork goals, live progress and shared continues | `make -C .local/fallback-724d2c3 native-classic` | `dist/Last-Heart-Windows-724d2c3.zip` |
| Fighter-select route and original field labels | `make -C .local/fallback-296f358 native-classic` | `dist/Last-Heart-Windows-296f358.zip` |
| Playable Sanctuary before fighter-select previews | `make -C .local/fallback-559093c native-classic` | `dist/Last-Heart-Windows-559093c.zip` |

The 9ffe9ff guest guide describes the ballot. Follow the [playable Sanctuary controls](play.md#sanctuary) for the walking room. To leave without healing, P1 runs to the portal.

To use the last build before Encore, pair `make -C .local/fallback-1109d9b native-classic` with `dist/Last-Heart-Windows-1109d9b.zip`. That pair supports the Sanctuary, Themed teams and Teamwork goals.

To use the build from the first Solo playtest, pair `make -C .local/fallback-ae2f1e9 native-classic` with `dist/Last-Heart-Windows-ae2f1e9.zip`. That build predates selectable rules.

To play Classic before fight challenges, pair `make native-classic-original` on this prepared host with `dist/Last-Heart-Windows-2ac9dd1.zip` on Windows. The host backup is in `.local/fallback-2ac9dd1`. Use a fresh extraction when changing versions.

To play with the last two-fight build, close both games. Use `make native-original` on this prepared host with `dist/Last-Heart-Windows-3d1313f.zip` on Windows. This local backup is in `.local/fallback-3d1313f`. For the two-fight game with the current ZIP, just run `make native-host`.

For the earlier diagnostics fallback the host can run `make native-fallback` (optionally `PRACTICE=1`) using the preserved local copy in `.local/fallback-82aca5b`. The guest must use a fresh extraction of `dist/Last-Heart-Windows-82aca5b.zip`. The two revisions cannot pair. This local backup includes the replay fix and predates the diagnostics.

## Reproduce the Linux checks

Run `make native-check` for two practice fights, a split vote, heal and retry. Use `make native-live-check` to drive each window in turn during an unassisted fight. Both need the [window test dependencies](play.md), iproute2, util-linux and a kernel supporting user namespaces and netem. The tests exchange real one-use codes without STUN. Only the transport runs in the impaired test network. Each game gets its own loopback namespace and disposable profile. Test logs stay in `.local/arena`. Both tests require matching recordings, observed rollback, measured packet loss, matching scores and confirmed results. They cannot establish physical controller latency or Internet reachability.

Use `COOP_TEST_CLASSIC=1 make native-check` for a repeatable Classic opener, Stand Together reward, split vote, heal, wipe and continue. Both seats must report identical setups and recordings across three games. Use the same flag with `make native-live-check` or the Wine checks below. For the shared-screen version run `COOP_TEST_CLASSIC=1 python3 tools/arena_window.py practice`. Run `make test-classic-room` for full campaigns across all lengths and difficulties using simulated combat reports. Run `tools/arena/classic-roster.sh` for 13 separate practice openers with two headless Linux clients. It checks stage, fighters and CPU levels in both replay headers and compares the recorded fighter states.

Run `tools/arena/challenges.sh` to play six scripted opening fights across all four goal types on two headless Linux clients. The test includes both Guard targets and a late Quick Clear finish that must earn nothing.

To exercise the late attack on retry, run `COOP_LATE_RETRY=1 make native-check` or `COOP_LATE_RETRY=1 tools/native/wine.sh native`. The test pauses delivery of P2’s game packets for 800 ms after online frame 329 on the retry. It requires a rollback across the knockout and the correct P2 attack on replay frames 207–211. If packet loss or timing prevents the trigger, the test reports that it missed the intended condition.

## What has been verified

The [morning checks](../.scratch/campaign/issues/16-release.md) used two isolated clients on one Linux computer. The packaged Windows guest under Wine crossed the portal without ending Rest. P1 led the exit. Both recordings agreed on the save, the next heal and all three fight codes through Balloon Club. The [Solo clear](../.scratch/campaign/issues/61-boss-clear.md) used a scripted player and a level 7 CPU teammate with assisted enemy starts. A real pair still needs to test the internet connection, controller feel and a full Run together.

The [Classic build checks](../.scratch/campaign/issues/04-build.md) cover local play and a packaged Windows guest under Wine against Linux. Both machines agreed on a split vote, heal, team wipe and continue with matching replay codes for all three games. Separate tests exercise full routes with synthetic wins. The [two-computer playtest](../.scratch/native/issues/04-live.md) is still open.

Two Linux clients on one computer exchanged private invites, recorded independent live movement and completed a separate practice Run through a split vote, healing and retry. Their recordings agreed with simulated loss and roughly 80 ms round-trip delay. The Windows executable also ran under Wine against Linux. A live test recorded independent movement and matching fight codes with 80–85 ms median ping. Software rendering produced stalls, so these tests do not establish how responsive it feels with two people.

An earlier build could save a predicted knockout before the last remote input arrived. The paired recorder now waits for the stable game report and replaces rolled-back frames before scoring and saving. This does not change input delay. Use a fresh extraction of the current ZIP on Windows. See the [replay regression test](../.scratch/native/issues/06-replay-tail.md).

## Build native Sanctuary objects

On a prepared Linux checkout, run `make engine-rooms` with GCC and G++ 14 or newer, Cairo and DejaVu Sans Bold. Rebuild the desktop menu with `make build/last-heart-home`. The build generates a texture atlas locally. The first build fetches the pinned source submodule and builds a private game library. Subsequent `tools/arena/build.sh` runs refresh it automatically. Stock installs still work without this step.

For a matching Windows ZIP, put MinGW-w64 GCC and G++ 14 or newer on PATH or under `.local/entities/mingw/usr/bin` before running `make native-portable`. Use a fresh extraction. The older source-only guest builds a stock client. Room codes and direct invitations check that both computers have the same build and engine support.

For a local run using the desktop quick menu with the private game library, set `COOP_GAME_MENU=0`. On a prepared Linux test host use `COOP_GAME_MENU=1 make test-home-window` for the game menu, roster and fight. Add `COOP_TEST_PARTNER=1` for the CPU partner check or `COOP_TEST_LIBRARY=1` for settings, a Run Code round trip and a preset launch. See [campaign rendering](adr/0007-campaign-rendering.md).

To rehearse the original presentation locally, launch with `COOP_STAGE_OBJECTS=0`. The flag has no effect on paired games. To return the checkout to a stock build, move `.local/entities` out of the checkout and rebuild both hosts. The disc and original release stay untouched. See [the Sanctuary engine decision](adr/0006-sanctuary-objects.md).

## Build the portable ZIP on Linux

The prepared checkout uses xwin 0.10.0 with the x64 Windows SDK 10.0.26100 and MSVC 14.44 headers and libraries. Supply a locally provisioned SDK via `XWIN_SDK` or run `xwin splat --output .local/portable/sdk` and review the Microsoft terms when prompted. Provide clang-cl, llvm-lib, llvm-rc, llvm-mt, lld-link (or the Rust LLVM linker), CMake, Ninja, Git, uv, Python 3.11 and the original Windows archive at `.local/arena/windows.zip`.

Run `make native-portable`. The build uses a separate pinned checkout, skips the static translator unused by the source host, reuses the verified release's four unchanged DXIL shaders and cross-links an x64 application with the MSVC ABI. It fetches the digest-checked Python 3.11.9 embeddable distribution and installs pinned Windows wheels into the archive. Rebuild the Linux host after any shared code changes. `make native-kit` still generates a source-only alternative for building directly with Visual Studio 2022.

## Check the actual ZIP under Wine

`tools/native/wine.sh native-live` drives the packaged Windows guest alongside a Linux host. `tools/native/wine.sh native` exercises Rest and retry. Set `COOP_CHECK_COMMANDS=1` to also exercise `Check.cmd` and `Report.cmd`. Both use the same disposable X server, private network and verified local copy of the release ZIP. The Wine prefix lives under `.local/portable/wine-data`. Each run extracts the guest into a fresh `Windows Guest.XXXXXX` folder there. Its replay links stay valid for later comparison. These optional development tests expect Proton Experimental's files directory (override with `PROTON_ROOT`) and an extracted matching Arch vulkan-swrast package under `.local/portable/mesa`. The simulated link adds 20 ms to each of four loopback traversals per round trip, including the Windows relay. Neither the real Internet nor an actual Windows PC, audio device or adapter is exercised. See the [two-player check](../.scratch/native/issues/04-live.md).

### Check Adaptive from the first fight to the Boss Duo

On the prepared Linux checkout, `make pro-ai-check` must find the four base models. This optional rehearsal uses scripted inputs in a private display. Fight one and its retries start the rivals at 300%. Later fights start them at 0%. The two player ports stay with the host and guest, including when they share a continue.

```bash
MELEE_DISC="$PWD/.local/disc.iso" COOP_VIRTUAL=1 COOP_CAPTURE=1 \
  COOP_TEST_ADAPTIVE=1 COOP_TEST_NATIVE_REMATCH=1 COOP_CHECK_COMMANDS=1 \
  tools/native/wine.sh native
```

This is the themed seven-fight route. Fox and Falco start at 22f, the next five fights use ordinary opponents, and Marth joins Peach at 20f in the finale. The script allows up to 16 continues per fight before the finale. Easy mode itself has unlimited continues. A long fight can keep the rehearsal running for up to 30 minutes while both recordings advance every three minutes.

This check requires a Boss Duo retry. For a first-attempt victory, use `COOP_TEST_NATIVE_RUN=1` in place of `COOP_TEST_NATIVE_REMATCH=1` to stop after one finale. To recheck the saved session without restarting the game, use `PYTHONPATH=tools python3 tools/native_run.py /path/to/native.folder --ai adaptive --rematch`. Omit `--rematch` for the one-attempt check.

### Play both branching campaigns through the finale

Run these optional checks from a terminal on the prepared development machine. They use the same private display and simulated connection as the shorter checks. The packaged guest and Linux host must match.

```bash
STAGES=home COOP_TEST_NATIVE_RUN=1 COOP_TEST_JOURNEY=adventure COOP_TEST_MENU_RELEASE=1 tools/native/wine.sh native
STAGES=home COOP_TEST_NATIVE_RUN=1 COOP_TEST_JOURNEY=roguelike COOP_TEST_FORGE=bell COOP_TEST_LAST_FORK=left COOP_TEST_MENU_RELEASE=1 tools/native/wine.sh native
```

Both examples take the Captain before fight four. Adventure takes the Gauntlet before fight six. The Roguelike example visits the final shop with Rescue Bell. Use `COOP_TEST_LAST_FORK=left` to take the Shrine or last shop and `right` (default) for the Gauntlet or event.

These examples use Home mix to put the two-stock Captain on a smaller stage. Omit `STAGES=home` for the featured Curated stages, or use `STAGES=competitive`. Practice assists the opener with 300% opponents. Later rivals start at 0%. The script compares both clients’ votes and resources, checks every fighter’s starting stock count against the replays and verifies every confirmed result. The scripted players can use up to 16 continues per fight on the way to the finale. This limit only stops the check. Easy still gives players unlimited continues. It stops after the first Boss Duo result, win or loss. Omit `COOP_TEST_NATIVE_RUN=1` for the short check ending after fight two. Set `COOP_CAPTURE=1` to keep screenshots with the private test logs.
