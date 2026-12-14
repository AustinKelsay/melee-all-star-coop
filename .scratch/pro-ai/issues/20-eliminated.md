# Distinguish a final KO from a dropped rival controller

Status: resolved
Blocked by: 19

## Player outcome

Friends can play through a rival's final KO without disrupting the other fighter or losing verification of the controls that still matter.

## Acceptance checks

Investigate the Pro+ 1055 recording on the shipping pair. Preserve checks for input gaps with stocks remaining, stale control, transformations, missing frames and the wrong controller. Use the last recorded stock and applied controller input as evidence. Check the same fighter in later attempts and keep live control and guest reporting covered.

## Comments

- Seed 1055, native.aub8o5zg. Both peers ended P4 Luigi at frame 248 with zero stocks. The session reported a second start at 927 and no queued decisions there. The paired verifier called it an active target change.

- The host and guest both recorded 60 zero-stock frames after Luigi lost his last stock, with last state and applied pad on frame 248 and 50 distinct pad values. P3 remained active through 1518. The two P4 starts were at 0 and 927. The second is outside the active recording. A real controller gap on either surviving fighter would still fail verification.
- A failing `test_a_post_ko_restart_cannot_hide_an_active_controller_gap` now passes. Ignore a restart only after a one-stock port's final recorded frame when the post and applied pad end together, there are no holes since frame 0, the last stock count is zero, the fight is still confirmed and the policy had an earlier start. Missing controls, a restart on a live frame or on the last input, a truncated recording and an unconfirmed gap all fail closed. No gameplay changes.
- `make -s test` passed in isolation, including 192 Python tests. Checked the saved 1055 pair again via `pro_replay.check_trained_seats` (21,900 matching fighter states and confirmed controls), and `PYTHONPATH=tools python3 tools/native_run.py .local/arena/native.fd2jygvq --ai adaptive --rematch` passed through the final retry.
- `COOP_TEST_PLUS=1055 COOP_TEST_PRO=1 COOP_VIRTUAL=1 COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 COOP_CHECK_COMMANDS=1 SANCTUARY=walk tools/native/wine.sh native` with the local disc and pack passed from a fresh ZIP on `dc1c17c685495ed27697a704`. `native.71frdr0c` reproduced the same opener, with the same 5,298 states and fight code. Fight two played out differently between runs, but its 12,040 states, controls and report matched across the two peers. Simulated link only, 769 drops, 1,438 rollbacks including 33 in the room, zero desync or late answers.
- This verifies controller continuity during combat. Separate worker traces from issue 14 show the runtime can still spend computation on a stockless fighter after its last recorded input. Check whether that can be skipped safely before release.
