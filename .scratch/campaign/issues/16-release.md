# Check overnight Classic builds together

Status: ready-for-agent

Blocked by: 08, 09, 10, 11

## Acceptance checks

Reconcile the latest playable work, run the suites and a fresh paired rehearsal, confirm the installed versions match, and update player instructions and fallback notes. Record any unfinished work separately from the physical online check.

## Comments

The morning verification is scheduled for 6 AM Central on December 12. Tickets 12–15 have been checked together on build 3a2a5aa04727496a59b4e5d6. The next feature and playtest work is in 17–23. If a later build needs recovery, the working pair is `make -C .local/fallback-bddbc2b native-classic` and `dist/Last-Heart-Windows-bddbc2b.zip`.

Doubles and Double Act landed in 45–48. The Linux scan fix in 49 is in the matched pair `afcd056f1b02134299f76deb`. Recovery copies are `make -C .local/fallback-e483d16 native-classic GOALS=doubles SEED=33811` and `dist/Last-Heart-Windows-e483d16.zip`. The previous pre-fix trophy pair is preserved at 3946a6b. For the next integration check use `COOP_CAPTURE=1 COOP_TEST_GALLERY=1 COOP_TEST_DOUBLES=1 COOP_TEST_CLASSIC=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` on the current build. The final scan change has only been exercised live on Linux. Check for repeat SDL aborts. Keep the physical test separate.

The e483d16 guest recheck passed in [50](50-paired-scan.md).

Tickets 50–56 added opt-in Boss Duo, finale clear marks, Sunrise, a longer native verifier and a private finale card. The matched Linux host and Windows ZIP are 05d7c6070aae65eb6a437028. A byte-checked fallback is `make -C .local/fallback-dc2cc50 native-classic LENGTH=7 FINALE=boss` with `dist/Last-Heart-Windows-dc2cc50.zip`. Use the current checkout for the corrected verifier. The first complete Wine recording set is preserved privately for `python3 tools/native_run.py .local/54-verified`. See 57 for the fresh live check. The 6 AM release gate and human Windows hardware test remain open.

Tickets 58–60 added the optional rival stock display, the Sanctuary team card and a verified paired rematch. Build `a19642779c19ebb6db123f82` has byte-matched recovery copies at `make -C .local/fallback-6e190f1 native-classic LENGTH=7 FINALE=boss` and `dist/Last-Heart-Windows-6e190f1.zip`. Recheck the private Wine rehearsal with `python3 tools/native_run.py --rematch .local/60-verified`. Real Windows hardware and the morning release gate remain open.

The score logging correction in 61 supersedes 6e190f1. Linux and the packaged Windows guest passed the split, team card and heal on `c579092c1d1ef24b1f3feb18`. Use `make -C .local/fallback-9ffe9ff native-classic LENGTH=7 FINALE=boss` with `dist/Last-Heart-Windows-9ffe9ff.zip` for byte-checked recovery. The 16-scene paired retry was recorded on 6e190f1. The newest Easy test is a verified stopped loss with both goals earned. Check ticket 61 before claiming a live clear. No change to the 6 AM release gate.

Tickets 61–64 add verification and local media only. The 9ffe9ff pair is unchanged. Recheck the actual assisted Solo clear with `python3 tools/full_classic.py .local/arena/play.ElpxGC` and the new five-scene Windows guest rehearsal with `python3 tools/native_run.py --milestone .local/62-verified`. Both are private. In the paired two-process test, simulated wins verified that both players must confirm a new Run. The Windows guest used Wine, not a physical Windows system. No paired human victory claimed. See `dist/Rest-to-Victory.pdf`, its Lite version and `dist/Playable-Sanctuary/First-Clear/First-Clear.mp4`. Keep the release gate for 6 AM.
