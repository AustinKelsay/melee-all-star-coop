# Keep the guest report in step with the confirmed fights

Status: resolved
Blocked by: 08

## Acceptance checks

Use combat ordinals for fight codes and scene numbers for recordings. Show the room under its own name and keep its connection statistics. Keep interrupted or unconfirmed games distinct. Retain ordinary reports without a room, the same fight signatures and the allowlist for private data. Check saved recordings and a fresh Windows ZIP under isolated Wine.

## Comments

- The first successful Adaptive and Adaptive+ guest runs include two fights and one Sanctuary visit. Both sessions confirm games 1 and 3 and room 2. `Report.cmd` attaches the second fight's code to room 2 and reports the confirmed second fight as an unconfirmed third fight. Command-line receipts are correct.

- Added an integration test with three distinct replay codes, five connection summaries and two room confirmations. It failed when the third and fourth rows received the wrong labels. Command-line receipts and saved reports now share the recording order. Room confirmations never get combat signatures. Verified an interrupted room, a clean connection without peer confirmation, a missing middle replay, bad or incomplete network summaries and the legacy session logs.
- Regenerated the reports against the original Adaptive and Adaptive+ paired recordings. Both sides now show fight one, Sanctuary one and fight two with the original two matching fight codes and the correct connection statistics. The new paired check rejected both historical bad reports using only host receipts and the guest's saved text.
- Added a failing check for stale Python report files in the ZIP. Repackaged both scripts and checked their bytes even when the protocol build stays the same. `PYTHONPATH=tools:tests python3 -m unittest test_native test_preflight test_native_campaign_modes test_windows` passed 32 tests in a private network namespace.

- `COOP_TEST_HEAL_UNDO=1 COOP_CHECK_COMMANDS=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk COOP_VIRTUAL=1 tools/native/wine.sh native` on `bf4a074ac334559209845e11` passed using a fresh extraction and ordinary opponents. The Linux and Windows clients confirmed the opener, a heal, undo and re-agreement, then the next fight. The guest file had the host's two codes and a separate Sanctuary entry. 433 packets dropped, 81–83 ms median ping, 998 rollbacks, peak 7, 33 in Sanctuary, zero desyncs. The disposable test closed at the next Rest. A real PC and network remain untested.
