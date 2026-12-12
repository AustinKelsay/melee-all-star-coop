# Verify a longer Boss Duo Run with the packaged guest

Status: resolved

Blocked by: 53

## Acceptance checks

Drive an Easy Short Boss Duo through native Practice on an isolated display. Compare both recordings, independent stock and reward expectations, confirmed room decisions and retry damage. Test both confirmed wins and losses. Keep retries bounded. Report where the scripted team actually got to. No test shortcuts in the playable build.

## Comments

- Added a bounded scripted test with `COOP_CAPTURE=1 COOP_TEST_NATIVE_RUN=1 tools/native/wine.sh native` and a separate recording audit with `python3 tools/native_run.py PATH`. Both use the existing game and unmodified Windows kit 05d7c6070aae65eb6a437028. This is isolated loopback with Wine and simulated loss. Only the first enemies start at 300%.
- The first test reached the Boss Duo and stopped on the old history comparison after the final loss. For the last KO in scenes 9 and 12, one peer still reported one stock in ReportGame's auxiliary synced sample. The confirmed stock field, replay state at every recorded frame, final damage and fight signatures agreed. Only normalize a zero-stock zero-percent KO with a 0 or 1 auxiliary sample in the diagnostic. Reject all changes to final stocks, surviving samples, damage and port order. The game and peer confirmation protocol are unchanged.
- Added failing tests for the missing rehearsal and the stale sample. 65 Python tests passed. Re-audited the earlier local Hard Encore victory and Boss Duo loss. The new independent audit passed all 15 scenes and all nine matching combat codes on this Easy Run. Across both clients there were 5,742 rollbacks up to eight frames. Six portals, Stand Together earned, Guard P2 left open on defeat then missed with +43%, continues on fights five and six. The team reached Boss Duo with no Hearts at 65% and 90%, with the recorded 1/1/2/2 stock rule, and lost there. The test stops on the first finale outcome. No physical hardware or public connection used.
