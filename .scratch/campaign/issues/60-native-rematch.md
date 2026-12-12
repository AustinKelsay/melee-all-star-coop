# See the new team card and retry the optional finale over rollback

Status: resolved

Blocked by: 59

## Acceptance checks

Use two isolated peers, one the packaged Windows guest. Browse team stats independently and test a real Boss Duo rematch. Cross-check the live stock order, confirmed results, best effort and team totals against the recordings. No private data in Git. Keep the earlier fixture and verify the matched fallback.

## Comments

- Added a separate rematch scenario to the paired test. Tests first failed for the missing retry policy and for the requirement that both sides acknowledge the right fight number. The rehearsal now reads the team card on each side in turn and captures the other computer's field. Neither visit changed the votes.
- `COOP_CAPTURE=1 COOP_TEST_NATIVE_REMATCH=1 tools/native/wine.sh native` passed with the packaged Windows guest under Wine on a private simulated link, Easy 33811, 80–84 ms match medians and 6,484 rollbacks. Only the opener started rivals at 300%. Both games agreed through six portals and three continues, including the last fight. No career entry. No physical Windows or internet test.
- The guest saw 37% and 8% at Rest 2. After the retry of fight 5 the host saw P2 earn both KOs and reach four total, plus 43.4% taken and 43% carried. The guest saw the Guard P2 miss on the field. Captures are private in `dist/Playable-Sanctuary/Team-Stats`.
- The duo reached the boss at 65% and 90% with zero Hearts. They lost twice with 0 of 4 stocks taken. The rematch started at 0% each and restored both rival stocks on each side. `python3 tools/native_run.py --rematch .local/60-verified` passed 16 paired recordings with ten matching fight codes. Changing the guest's best to 1 on a copy failed. The earlier 15-scene fixture passed the ordinary check and correctly failed the rematch check.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed with 67 Python tests and 7,776 presets. Native preflight, portable ZIP verification and 144 route comparisons passed. Compared the Linux executable, version file and ZIP byte for byte with the 6e190f1 fallback.
