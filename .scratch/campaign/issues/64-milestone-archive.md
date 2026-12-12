# Recheck the paired portal session offline

Status: resolved

Blocked by: 62

## Acceptance checks

Run the saved five-scene rehearsal through the paired verification entry point. Require the exact two visits, both players' inputs, the guest excursion, matching receipts, scores, levels and carryover. Keep the two Boss Duo checks distinct and fail on a partial archive or mismatched codes.

## Comments

- Previously the CLI only accepted long Boss Duo recordings. Added a separate `--milestone` check. Tests first failed on the missing switch and missing file sequence check. A copy with the first exit removed from both logs still passed until explicit visit, vote and exit order validation was added.
- `python3 tools/native_run.py --milestone .local/62-verified` passed on the archived Wine rehearsal, five matched scenes and three fight codes. It verifies both slot assignments, the jump and wait, the save and heal, the first goal and survivors. A missing exit in both logs, a missing guest launcher receipt and combining mutually exclusive modes all failed as intended.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed with 77 Python tests and 7,776 presets. Both native Boss Duo archives, the Solo clear and the explicit stopped-loss check passed separately. Preflight and portable validation agreed on c579092c1d1ef24b1f3feb18. All 144 prior route snapshots matched. The Linux binary, version and Windows ZIP are byte-identical to the 9ffe9ff backup. Offline recheck only.
