# Know when the team earns a trophy

Status: resolved

Blocked by: 17

## Acceptance checks

Celebrate a newly earned milestone in the game using confirmed outcomes. Distinguish a first award from an existing trophy. Preserve progress on early exit. A split ballot, duplicated result, continue or relaunch must never issue an extra award. Exercise the feature with a disposable career and an unassisted game.

## Comments

- The eligible host starts with the confirmed career mask. A new Teamwork notice appears in Rest, with the completion medals above the results. A split clears the visible notice. Preview, guest and practice sessions skip awards. Progress still comes from the original versioned result log. No overlay writes career events.
- `make -j4 test test-pads test-classic-room` passed. Checked duplicate and split reports, the resumed attempt, crossing a Run boundary, multiple new awards at once, all five medals, relaunch and skipping directly to a rehearsal finale.
- Built Linux and the Windows ZIP, ran both preflight and package checks at c29202f589b91c86ace166ee. On the preceding archived pair 0e80a52 the Windows gallery regression rehearsal also completed both fights and the room without manual input, 378 drops and 1,007 rollbacks including 34 in the room with no reported desyncs.
- Played two normal-strength Solo openers on separate isolated Xvfb displays with scripted keyboard input and temporary careers. Reproduce with Easy, seven fights, Vanilla AI, no items, level 9 Sheik as partner, Fox using the C-stick. Seed 198 finished in 1,911 frames with both alive and one new Teamwork medal. Seed 3 finished in 3,058 frames with P1 knocked out and no medal. Closed after confirmation without finishing the Run. Reading each temporary record twice returned the same single win and the expected zero or one bonus. No real player records changed.
- The captured KO exposed a brief wrong-screen prompt before loading Rest. A failing controller test now covers it. Wait for the room's first nonnegative frame before displaying its field controls. Updated the test to pass fresh game settings per scene, as the engine does. `make -j4 test test-pads test-classic-room` passed on the corrected code with 48 Python tests. Rebuilt and verified the matching pair at 43d16ab47b756acbeecaff63.
- In a follow-up, the fresh Solo career reached Rest and showed the first medal above the loading card and in the room after the transition fix. One concurrent replay of the returning career disconnected after frame 1110 with no result or award. No cause established. Tested this case separately.
- The returning career ran successfully on its own. That attempt finished with P1 knocked out and no new medal. Reopening the disposable record confirmed two wins and one bonus in total. No progress from the disconnected session.
