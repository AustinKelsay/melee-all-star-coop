# Choose a cosmetic earned through teamwork

Status: resolved

Blocked by: 17

## Acceptance checks

Offer an optional visual reward for an existing confirmed milestone. Use original menu art. Keep the default look available. The choice stays on the local machine and has no effect on simulation, input, challenge distribution or rollback. Check a locked profile, an unlocked profile, selection, persistence and reset.

## Comments

- In an eligible lobby, hold Z and tap X in the trophy room. On keyboard use Q and H, or O and L for shared-screen P2. A fresh press switches between the original Starlight and the earned Aurora. No separate confirmation or Ready press. A held jump on entry is ignored.
- Only the local host gets the one-byte preference file and only after Teamwork appears in the confirmed career. The colors and moving light curtains draw in the existing menu canvas. No gameplay, ballot, invitation or replay fields changed.
- `make -j4 test test-pads test-classic-room` passed. The preference test covers held inputs, no career, missing storage, a different unlocked medal, Teamwork, reopening and resetting. Linux build, Windows portable, host preflight and ZIP verification passed on 788d4c023d4460ba38b87fe8.
- Three private Xvfb launches against the two temporary careers from ticket 19 passed. A locked profile created no preference. The earned profile changed to Aurora, wrote 1, relaunched with Aurora and returned to Starlight on writing 0. Inspected the gallery and both lobby states. No changes to player files or real controllers.
