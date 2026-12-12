# Follow a complete Classic Run from character select to the end

Status: resolved

Blocked by: 13, 14, 15

## Acceptance checks

Exercise a short seeded Run through multiple real engine fights and the finale, comparing both recordings and confirmed progression. Try the optional settings together. Keep any scripted or assisted run visibly separate from real player records. Record exactly which fights were played and which were simulated. Preserve the manual two-computer check.

## Comments

- Added `COOP_CAPTURE=1 python3 tools/arena_window.py full` to exercise a fixed Hard Classic with Progressive CPUs, Curated items, Themed lineup, Teamwork, Encore and playable Rest. The CPU opponents start at 300% in all fights only for this explicitly flagged, virtual, local Practice. It is unavailable through the normal Solo, native or live match launch. All outcomes still come from the game. The launch cannot register a career.
- Checked the replay auditor against the earlier zero-damage finale rehearsal first. It correctly rejected a zero-damage opponent in place of the expected Practice handicap. The route auditor checks both players' post-frame states and inputs, actual lineup and level, item switch, stocks, starting damage, score and Heart history. A disconnected or partial route cannot pass.
- The first attempt terminated at the third Sanctuary visit. The three completed fights and first two visits passed independent replay and score checks. No clear claimed for that attempt. Repeated from fighter select.
- `make -j2 test test-pads test-classic-room test-classic-presets` passed with 49 Python tests and 3,888 presets. Both platforms built and passed preflight and the portable verifier at 999a5a2cfa000d859b0c018d. Corrected recap wording for a single continue and an unfinished goal after the final loss. Rebuilt both and rechecked at 642986b342cfd7b6c26dae04. The route test started before the wording change. The manual two-computer check remains separate.
- The repeat reached team victory. All seven fights ran in two actual game clients, with six playable visits, a wipe on Encore and one successful replay of the finale. Eight assisted combat attempts, six visits, zero simulated victories, zero career entries. The team gained one Heart from Fast Friends and spent three, missed Cover Me and completed the final three visits with none. Both recordings show the KO revival, 34% and 100% into the finale and 0% each on continue.
- The running driver waited for continue number 13 instead of combat attempt 7, even though its inputs already launched the retry. Corrected it to subtract visits. Captured the final victory recap and closed the isolated window separately. `python3 tools/full_classic.py .local/arena/play.8AcP3a` passed the full comparison of all 14 scenes, the corrected continue marker, route, item rules, CPU progression, score and carryover. The revised live driver still needs a clean uninterrupted rerun. Use the saved audit for an independent check. No real player, physical pad or Internet test.
- The final build also shows x2 beside the extra-stock opponent and Ready at zero Hearts. These two label changes and the recap plural correction came after the images. Linux and Windows preflight and portable checks passed at 0738fef48db36cdde62ebec4. Earlier working pair c6aa43e is still available. Recap stills are in ignored dist/Playable-Sanctuary/Recap.
