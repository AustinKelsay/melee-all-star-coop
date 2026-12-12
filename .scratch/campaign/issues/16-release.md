# Check overnight Classic builds together

Status: ready-for-agent

Blocked by: 08, 09, 10, 11

## Acceptance checks

Reconcile the latest playable work, run the suites and a fresh paired rehearsal, confirm the installed versions match, and update player instructions and fallback notes. Record any unfinished work separately from the physical online check.

## Comments

The morning verification is scheduled for 6 AM Central on December 12. Tickets 12–15 have been checked together on build 3a2a5aa04727496a59b4e5d6. The next feature and playtest work is in 17–23. If a later build needs recovery, the working pair is `make -C .local/fallback-bddbc2b native-classic` and `dist/Last-Heart-Windows-bddbc2b.zip`.

Doubles and Double Act landed in 45–48. The Linux scan fix in 49 is in the matched pair `afcd056f1b02134299f76deb`. Recovery copies are `make -C .local/fallback-e483d16 native-classic GOALS=doubles SEED=33811` and `dist/Last-Heart-Windows-e483d16.zip`. The previous pre-fix trophy pair is preserved at 3946a6b. For the next integration check use `COOP_CAPTURE=1 COOP_TEST_GALLERY=1 COOP_TEST_DOUBLES=1 COOP_TEST_CLASSIC=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` on the current build. The final scan change has only been exercised live on Linux. Check for repeat SDL aborts. Keep the physical test separate.

The e483d16 guest recheck passed in [50](50-paired-scan.md).
