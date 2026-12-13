# Keep the adjacent playtest report compatible with Solo Pro records

Status: resolved
Blocked by: 13

## Acceptance checks

Bring the finished adjacent desktop and reporting changes into this checkout. Give a confirmed version 5 Solo record the same priority as older records when determining difficulty. Check a real seven-fight log and retain the report's separation of virtual tests, assisted play and physical sessions. Do not modify a live checkout, a session or any career file.

## Comments

- The latest main change `5367c25` adds a private read-only report and route cards in separate files. It matches records 1 through 4. The trained partner uses version 5 with the same difficulty position and an extra field at the end. The opener's level happens to give the right value in the complete Solo recording, so also test a partial recording where that fallback is ambiguous.

- Brought in `5367c25` on the trained-fighter branch only. A partial Easy fight six first failed as Hard. The report now shares the complete record decoder and difficulty names with `tools/records.py`. A partial or malformed partner record cannot override the estimate.
- `PYTHONPATH=tools:tests python3 -m unittest test_playtest_report test_records` passed all 27 tests. `python3 tools/playtest_report.py --root .local/arena/play.XT3Awm --json` reported scripted Solo, Easy, seven wins in 16 attempts, nine continues and two matching seats. The fight-six excerpt also read Easy. Three more saved virtual Solo and native sessions remained scripted. The report contained neither a raw path nor a session name. No live data or career database was needed.

- The settings reader matched eight real Pro, Adaptive and Adaptive+ selections and classified all as scripted. `make -s build/test-desktop build/last-heart-menu test-desktop-pads && build/test-desktop` passed, including both Boss routes and menu resume. The isolated desktop returned from Grid and Doubles. Track gameplay out of that menu under [integration](06-release.md).
