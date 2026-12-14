# Stop running a trained model after a final KO

Status: resolved
Blocked by: 20

## Player outcome

A long 2v1 need not compete with an eliminated fighter for CPU time. Preserve both controller streams, recovery and every playable input.

## Acceptance checks

Reproduce extra decisions on the current pair. Skip new inference only after the game confirms the last stock is lost and the fighter is asleep. Do not stop on a predicted stock change, a death with a respawn, a transformation, or a different player's KO. Reset on every fight. Preserve the number and ownership of pads. Confirm decisions stop, compare identical controls up to the KO, test a surviving fighter and a fresh retry, and rehearse both builds. A negative result should keep the working pair.

## Comments

- Issue 20 led to checking local instrumented copies from earlier investigations. In `native.eu4___6r` P3 received 571 model steps more than eight frames past the final recorded stockless input. In `play.rh3VWp` the guest controller produced 904 such steps in fight two. The observed action was Sleep in all of them. The two fights from `native.aub8o5zg` had a combined 5,369 frames after a trained rival's last post, out of 9,342 potential rival frames. Those frames include skipped observations. Measure actual jobs and compare before claiming a benefit.

- A red score test and a red two-seat room test preceded the fix. Use the last state in the existing physical port's round history. It must show a known live fighter followed by a final zero stock report, with the entire eight-frame prediction window behind that report. The current entity must also be in Sleep at zero stocks. Return a neutral pad with recovery handled until the next live poll, keeping all controllers and packet formats intact. A live stock, a reversed KO, another player, a new fight or the death animation itself cannot trigger this. Only the private campaign calls the new check.
- `make -s build/test-score && build/test-score` and `make -s test-classic-room` passed, including corrected KOs, an unconfirmed last post, a respawning Captain, two-stock finale, other ports and fresh attempts. `make -s test` with network isolation (including 192 Python tests) and `make -s test-pads` with its own isolated devices passed.
- Measured both actual Linux controller objects with the checked Luigi model and the same synthetic observations. Reproduced the timing of the final KO from 1055, a later change of opponent and another 120-frame attempt. Counted the timing calls surrounding each inference. Frames 257–1518 used 1,262 decisions before and zero after. Both versions made 120 decisions after the retry. `cmp` verified identical numeric pad outputs for all 257 earlier polls and all 120 on retry. This controlled diagnostic is not a frame-rate measurement.
- Rebuilt `tools/arena/build.sh` and `make -s native-portable` from local caches inside a namespace without outside networking. `make native-preflight pro-ai-check`, the portable inspector and clean patch applications passed on `6a702e1331292891513189e9`. Verified SHA-256 copies of both binaries and the stamp separately from the previous recovery directory.
- On the first candidate (`native.u0segoif`) Luigi stopped at frame 257, but the engine asked for the sleeping player again after ReportGame at 1518. The earlier guard depended on an active fight. Both peers reproduced the bug in `tests/classic_room.cpp`. The final check relies on round history until setup clears it. The test now verifies retirement after the result and an active port in the following scene. The controller comparison still passes when the result closes the game on frame 1518.
- `COOP_TEST_CLASSIC=1 COOP_TEST_PLUS=1055 COOP_TEST_PRO=1 COOP_CHECK_COMMANDS=1 SANCTUARY=walk COOP_VIRTUAL=1 COOP_CAPTURE=1 tools/native/wine.sh native` with the offline pack and local disc. The first candidate reached frame 8,220 in fight two before the test's four-minute second-fight cutoff. On the final build, reran with a private copy of the driver allowing 720 seconds in fight two. The released game and rules were untouched by that test adjustment.
- Final build `native.vj9bmnj7`. P4 lost its last stock after frame 188, with its final pad and post at 248. The Windows guest stopped the model at 257 and did not start it again, including the final extra poll. The other fighters played through 1518. Both peers reproduced all 5,298 combat states and every applied pad from `native.71frdr0c` exactly and entered Sanctuary. See [06](06-release.md) for the cross-scene check. This was a simulated link on Linux with the packaged Windows guest under Wine.
