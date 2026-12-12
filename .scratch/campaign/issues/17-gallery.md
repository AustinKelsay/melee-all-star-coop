# See earned trophies in the lobby

Status: resolved

Blocked by: 10

## Acceptance checks

Show the five existing milestones and their locked conditions from a controller in Classic. Use the same confirmed local records as `make records`. Make the empty state useful. Returning must preserve the fighter and rules and must not ready either player. Test Solo, shared controls and a guest without local history.

## Comments

Pause here for the owner's playable Sanctuary request. Prioritize tickets 25 and 26. The unfinished gallery experiment was set aside locally and has no effect on the game.

- Resumed after both room tickets passed. Hold Z in the Classic lobby, or Q on either linked computer, or Q / O on one keyboard. Release and center to return. The gallery uses the same confirmed milestone calculation as the career report. Only a local five-bit summary and the existing totals reach the host UI. Guests see the requirements without the host's career.
- `make -j4 test test-pads test-classic-room` passed with 47 Python tests plus the compiled checks. Tested a simulated adapter in port 4, simultaneous directions, ready, settings and opt-in during release, P2 on a shared keyboard and a guest opening the gallery while P1 stays in the lobby. Checked an empty record, duplicated and out-of-order events and four synthetic milestones. Corrected the original fixture which occupied the second attempt with a deliberately invalid result.
- `tools/arena/build.sh`, `make native-portable`, `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed for 5bc1253cc3f81732c18892ed.
- The isolated Solo setup test passed with a temporary seven-win career from the records fixture. Four earned medals and the locked Comeback goal appeared, then fighter select, settings and the same trip through the portal. The synthetic career was never saved to the player's profile.
- Kept the Windows test's simultaneous Y, H, F and D presses in the hidden-input check. Y opened an invisible Arena text box on two attempts, confirmed by the engine log. Escape closed it and the same guest could ready again. The private campaign now keeps the underlying Windows keyboard chat handler out of its controls. The unmodified game and other profiles are unaffected. The display test checks for chat opening.
- The rerun after manually dismissing hidden chat passed both fights with matching recordings. The 43-second simultaneous host and guest clip in ignored dist/Playable-Sanctuary/Rollback starts after the first win, with no audio. The only later change to these clients was disabling that hidden keyboard handler in the private Windows window.
- Rebuilt and verified both packages at 1ed0e0f961fc82a42d3fc6f8. `COOP_TEST_GALLERY=1 COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk tools/native/wine.sh native` repeated the same keys without Escape. No hidden editor opened. Both seats could then opt in, ready and enter combat with the original fighters. Virtual keyboards under Wine and Xvfb only.
