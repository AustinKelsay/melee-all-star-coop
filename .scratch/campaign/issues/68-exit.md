# Know what will happen at the Sanctuary portal

Status: resolved

Blocked by: none

## Acceptance checks

Inspect the playable Solo and co-op room at widescreen and 4:3. Clarify ambiguous exit and Heart instructions where needed. Check saving, cancelling, agreeing, disagreement, no Hearts and P2 movement. Keep the existing portal and heal rules.

## Comments

For the December 12 Sanctuary pass. Rehearse the matching pair before handoff.

- The earlier wide room still prompted PICK after an agreed heal. Compact mode showed generic buttons even when only one player could accept. Added a shared prompt for both sizes and tested the solo, shared keyboard, guest controller, reversed leader, opposing proposals and empty supply cases before wiring it into the room. The existing portal code still decides the heal, votes and carryover. No combat or balance changes.
- Rebuilt the Linux host and Windows ZIP from the local caches. Both validated as 7d572911a959c5bdd8606e42. `make -j3 test test-classic-room test-classic-presets test-pads` passed 82 Python tests, C++ suites, virtual controller tests, six paired Sanctuary scenarios, disagreement and dropped message checks, and 7,776 preset round trips.
- `COOP_CAPTURE=1 COOP_TEST_STATS=1 COOP_TEST_CLASSIC=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` passed (.local/arena/native.h6_58c8y). The scripted Practice opener had assisted rivals. A split kept all four Hearts, the host saw Wait for P2, and the guest saw F AGREE. P1 cancelled, proposed again by crouching and P2 accepted. Both players moved. Both clients brought 0% and 8% into the next fight with three Hearts. Four matched scenes, 253 simulated packet drops and 326 rollbacks, including 59 in the room, with zero reported desyncs. This used Wine and software rendering in a disposable network namespace. Audio, actual device performance and two remote people remain unverified.
- The first Solo check stopped during combat. A fresh `COOP_CAPTURE=1 COOP_TEST_STATS=1 SANCTUARY=walk COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 python3 tools/arena_window.py setup` passed (.local/arena/play.KzeUhu). Checked widescreen and 4:3 views before and after picking P1. One-Two earned a fourth Heart. After undoing and choosing P1 again, the next fight started at 0% and 73% with three Hearts. Both recordings agreed.
- Checked the current and morning recovery pairs with `UV_OFFLINE=1 make -s -C .local/fallback-7d572911 native-preflight` and the same command in .local/fallback-20261212. The new Linux binary and dist/Last-Heart-Windows-7d572911.zip match the active copies byte for byte. The 06:09 build remains c579092c1d1ef24b1f3feb18. Both one-fight commands in the quick guide passed a Make dry run. The Doubles preview showed level 7 Ganondorf and Captain Falcon on Battlefield for fight 10.
- Two Hard retry attempts ended early with SIGTERM. A complete fresh `COOP_CAPTURE=1 COOP_CHECK_COMMANDS=1 COOP_TEST_SWEEP=1 COOP_TEST_GOAL_RETRY=1 COOP_TEST_CLASSIC=1 COOP_TEST_RULES=1 tools/native/wine.sh native-live` passed (.local/arena/native.wz1d7uwd). Check.cmd, Join.cmd and Report.cmd ran from the extracted package using the local cache. Two independent keyboard inputs, two matched unassisted losses at 0% starting damage, one shared continue, three Hearts unchanged and no goal payout. The simulated link dropped 199 packets. There were 50 rollbacks up to seven frames and no reported desyncs. Software rendering stalled frequently, so this verifies game state only.
- Rechecked `COOP_CAPTURE=1 python3 tools/arena_window.py fight-couch` on the final Linux build (.local/arena/play.5JIwa4). Both attempts passed the replay and no-credit checks. The 4:3 result showed P1 Ready and J for P2. Only the second confirmation restarted fight 10 at 0% against the same level 7 team. The harness closed its private session after checking both losses.
