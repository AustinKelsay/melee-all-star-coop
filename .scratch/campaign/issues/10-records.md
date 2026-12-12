# Keep confirmed Classic records

Status: resolved

Blocked by: 07

## Acceptance checks

Record best runs, teamwork milestones and totals using confirmed Play events. Expose records to the player. Avoid duplicate credits. Keep private data and network play independent.

## Comments

- Added an explicit post-commit record line for unassisted Classic play. The Linux launcher registers one source per qualifying Solo, shared-screen or native host session. The next eligible launch or `make records` imports complete events, even after a previous crash. The lobby summary and CLI use the same ledger. See [Classic records](../../../docs/records.md).
- `PYTHONPATH=tools python3 -m unittest discover -s tests -p test_records.py` passed six tests. Covered two seats, duplicate and copied logs, a torn last line, incremental reads, erased source logs, unregistered rooms, incomplete sequences, new lobby rules, retries, continues, milestones, bests and legacy import disagreement.
- Imported the first physical Solo clear from two matching prior-build client logs. Repeated import and `make records` showed one seven-fight clear, three wins together, one bonus Heart and three milestones. Private logs and the SQLite file stay under ignored storage.
- This verification covers local storage and recorded Solo evidence. Physical two-computer play remains on the native playtest ticket. The Windows guest does not store a career in this version.
