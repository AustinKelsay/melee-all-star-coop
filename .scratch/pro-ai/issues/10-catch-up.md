# Keep trained rivals moving through network time corrections

Status: resolved
Blocked by: 05

## Acceptance checks

Measure a real clock correction. An ordinary catch-up in continuous combat must not erase the trained rival's pending controller decisions or stall for an answer never requested. Preserve stock time sync, input deadlines, ordinary clients and fresh warm-up across discontinuities and restarts. Add a failing regression and run the packaged guest under simulated latency. Verify actual policy continuity and agreement on inputs and post-frames.

## Comments

- The initial paired Plus run caught repeated policy resets even with matching inputs. See the [roster trial](08-more-fighters.md). The earlier base Windows test had the same symptom in the logs. Its packet-loss and state-agreement checks alone do not demonstrate good controller continuity.

- `COOP_TEST_PLUS=112 COOP_TEST_ADAPTIVE=1 COOP_CHECK_COMMANDS=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk COOP_VIRTUAL=1 tools/native/wine.sh native` with the guest extracted into a fresh Wine folder timed out awaiting Sanctuary at frame 9,420. The P3 policy had 928 unexpected restarts. The new two-rival continuity check rejects this, the 30 restarts in a diagnostic sample and the 73 in the older base guest opener. Local no-advance traces still pass.
- Measured the first observation gap with an unshipped Linux trace executable and the packaged guest. During Slippi's three advances starting at frame 150 the game repeated each prior observation, then went from 26 to 28, 31 to 33 and 36 to 38 without a reset. I ended this diagnostic sample early, so it produced no final signatures. A local probe linked to the release inference object reproduced the loss of control on frame 28. `make test-pads` now includes the sequence, an unused advance, resets, a larger gap and opponent delay. The existing time synchronization still chooses every advance. Only the extra trained seat on that machine gets the notice.
- The Linux inference probe on `567f2bdab083b993bf687405` passed all 30 combinations of the six checked fighters and five reaction times. Each trial checked 40 advances, 39 due holds, 362 answers on schedule, three unmarked or invalid gaps, a target change and a fresh reset. Passed the patch sequences from clean pinned sources, both native builds, both cache checks, the packaged ZIP, local preflight and `make -s test-pads`.

- The same 30 combinations passed with the Windows inference object linked using clang-cl and run in an isolated Wine prefix. The runtime reports unavailable CPU topology in Wine. None of the six policies failed a step or missed a deadline. These are repeatable synthetic observations through the actual model objects, not a frame-rate test.
- Repeated `COOP_TEST_PLUS=112 COOP_TEST_ADAPTIVE=1 COOP_CHECK_COMMANDS=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk COOP_VIRTUAL=1 tools/native/wine.sh native` on `567f2bdab083b993bf687405` using a freshly extracted guest. Passed setup, both launchers, final reports, both recordings, approvals and clean exit. First-fight Linux P3 handled 117 advances, preserving inputs on all four retargets. P3 Luigi and P4 Sheik recorded 5,103 matching fighter states and confirmed inputs, with a longest Wait of 21 frames each. No trained seat ran in Sanctuary. A vote, undo and P1 confirmation spent one Heart at the portal. P1 was already at 0%, P2 carried 65%. The next fight with trained Yoshi and CPU Bowser matched 2,456 states. Both clients reported zero desyncs over 399 simulated packet drops, 81–82 ms median pings and 702 rollbacks including 31 in Sanctuary. Maximum rollback six frames. The host and ZIP were copied and hash checked in private recovery storage. No real link, native Windows or physical controller coverage.
