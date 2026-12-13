# Verify two live player pads against two trained rivals in the packaged guest

Status: resolved
Blocked by: 11

## Acceptance checks

Exercise a live-controls Classic invitation with a Linux host and a newly extracted Windows guest on the isolated rehearsal network. Choose the two players in the regular selector. Give both P1 and P2 movement and attacks through their own virtual windows, starting at 0%. Verify all four recorded pads, rival ownership, reaction settings, confirmed result, connection statistics and saved report. Keep the ordinary rehearsal intact. Do not use real local controllers, external peers or career files.

## Comments

- Paired tests so far use scripted Practice to get repeatable Sanctuary visits. The existing live rehearsal checks movement only and omits the model check. Its attack driver accepts Solo and couch only. The remaining risk is both live seats using their own pads while each machine controls one opposing fighter.

- The existing driver rejected `COOP_TEST_BATTLE_INPUTS=1` for native-live. Added failing tests for focusing each independent window, stopping between inputs at the result and rejecting mirrored attacks or attacks only in the predicted tail. `PYTHONPATH=tools:tests python3 -m unittest test_full_classic test_pro_ai` passed 57 tests.
- `SELECT=doubles SANCTUARY=menu COOP_VIRTUAL=1 COOP_CHECK_COMMANDS=1 COOP_TEST_CLASSIC=1 COOP_TEST_ADAPTIVE=1 COOP_TEST_BATTLE_INPUTS=1 tools/native/wine.sh native-live` with `bf4a074ac334559209845e11` passed on a fresh guest. Two independently controlled green players chose Dr. Mario and Luigi. Fox and Falco came from the Linux and Windows policies at 20 frames and both player keyboards moved and attacked through the ordinary input path from 0%. Both recordings agreed on 3,793 states and the confirmed pads, costumes, level, score, goal and report code. 182 drops, medians 82–83 ms, 222 rollbacks, peak 6 frames and zero desyncs. Scripted virtual input on one Linux computer with Wine, no physical players.
- Reran the stricter independent attack check against the completed recordings. It passed on both through finalization marks 937 and 932. The long Fox pause and missing Solo item view have their own checks before handoff.
