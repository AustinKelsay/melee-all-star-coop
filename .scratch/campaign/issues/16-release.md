# Check overnight Classic builds together

Status: resolved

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

### Morning verification, December 12

- Reviewed the brief, resolved tickets 12–15, and the recorded Solo clear in 61. `make -j4 test test-pads test-classic-room test-classic-presets` passed before review. The final rerun with `-j3` passed 78 Python tests, the C++ campaign and two-seat checks, virtual controller tests and 7,776 invite/preview presets. All 144 earlier previews matched.
- `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` agreed on `c579092c1d1ef24b1f3feb18`. No native source changes required compilation. Before repackaging, both builds matched the 9ffe9ff recovery copies. The packaged instructions incorrectly required two explicit confirmations when saving or out of Hearts. A failing package test and a stale ZIP check now protect the current instructions and three launchers. Repacked offline from cached dependencies. Compared all 822 ZIP members. Only START-HERE.txt and the included packaging source changed. Final SHA-256 is `80aa47b5e33438b88beda6304790df51d0e5971c381a76a9740a30e453efc640`.
- `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 COOP_TEST_MILESTONE=1 tools/native/wine.sh native` passed before the guide refresh. The packaged Windows guest and Linux host saved, healed and cleared the first named duo. Three matching fight codes across five scenes, 1,661 rollbacks, peak depth seven frames, 55 rollbacks in Rest. Only the first fight was assisted. `python3 tools/native_run.py --milestone .local/16-morning` passed on the saved pair.
- With the updated ZIP, `COOP_CAPTURE=1 COOP_CHECK_COMMANDS=1 COOP_TEST_SWEEP=1 COOP_TEST_GOAL_RETRY=1 COOP_TEST_CLASSIC=1 COOP_TEST_RULES=1 tools/native/wine.sh native-live` passed Check, Join and Report. Two unassisted losses, independent scripted movement, one shared retry, zero bonus payouts and zero reported desyncs. Medians 80–82 ms on a simulated link, 49 rollbacks and substantial software-rendering stalls. No claim about physical Windows, real internet connectivity, audio, adapter feel or human completion.
- `COOP_CAPTURE=1 COOP_TEST_STATS=1 SANCTUARY=walk COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 COOP_TEST_SCOUT=1 COOP_TEST_GALLERY=1 python3 tools/arena_window.py setup` passed on isolated Linux. Verified Solo selection, partner level 8, gallery, previews, stats in both widths, missed One-Two, free revival to 100%, undo, heal and portal. Fight two began at 0% / 62% with two Hearts.
- Rechecked the Solo clear, stopped loss, 13- and 25-fight archives, Hard Encore and Boss Duo, and both earlier native Boss Duo recordings. The two native archives ended in losses. Verified both new PDFs, embedded media and video decode. All four commands in `docs/quick-start.txt` passed dry launch and route preview checks. The local copy is `dist/Tonight.txt`.
- Recovery uses `make -C .local/fallback-20261212 native-classic` and `dist/Last-Heart-Windows-20261212.zip`. Checked both copies byte for byte against the active host and guest. Previous builds remain available. The [physical two-player test](../../native/issues/04-live.md) remains open. Keep balance decisions provisional until that playtest.
