# Carry the playable Sanctuary across the rollback link

Status: resolved

Blocked by: 24

## Acceptance checks

Extend the opt-in room to both native seats. Both computers must agree to use the playable room before starting. Derive treatment from confirmed movement. Require matching portal reports before changing damage, Hearts or fight number. Suppress speculative stage endings, duplicated reports and extra replay credit. Verify disconnect, loss and rollback on isolated peers, with an installed Windows guest under Wine. Keep existing invites working on the standard preset.

## Comments

Prioritize this before the gallery. The local preview deliberately excludes paired mode. The engine's Rest exit is method 6, with no winner. The room advances its transport counter without awarding a win. The campaign counter excludes visits. The standard rollback replay tail only holds method 3 and the result gate currently handles fights. Cover both before enabling the flag for linked seats.

- The host can offer `make native-classic SANCTUARY=walk`. Compatible Windows or Linux guests take their room type from the invite and echo it in the reply. Existing ballot invites still work. Each seat sees its own controls. Guide input stays on its own computer.
- Confirmed replay frames supply both players' choices. Method 6 waits for a stable engine report. The result exchange checks the visit, frame count, Run, fight, ballot, Hearts, damage and both choices before leaving. Only confirmed fights get comparison codes. Fixed an initial report bug that labeled the second fight number three.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed, including 3,888 preset round trips. The two-process harness covers 7, 13 and 25 fights with split votes, retries, duplicate reports, a disputed portal and a dropped peer. A replay test replaces a predicted portal exit.
- `tools/arena/build.sh`, `make native-portable`, `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed for 532fa8e29a38fdace35ba344. Prior working pair 711ec79 remains local.
- `COOP_CAPTURE=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk tools/native/wine.sh native` passed. Linux host and the extracted Windows ZIP under Wine, two disposable profiles, private virtual display and impaired isolated loopback. Two Practice fights and one walkable visit. Identical room states and confirmed inputs, including the guest using the roster, then crossing the portal independently. Both seats agreed on the exit and went from 5% and 8% with four Hearts to 0% and 8% with three. Both received the same two combat codes. 374 packet drops, 80–82 ms median ping, 1,004 rollbacks including 32 in the room, depth up to seven, zero reported desyncs. Software rendering under Wine also produced stalls. This checks consistency, not real-world latency. No hardware controller, physical Windows system or internet playtest. Captures stay under ignored dist/Playable-Sanctuary/Rollback.
- Follow-up with `COOP_TEST_WALK_SPLIT=1` and a private recording hook also passed on that pair. First exit split, four Hearts and 5% and 8% intact in the retry. Second exit matched and debited once. Both visits checked for identical states and inputs. 228 packet drops and 329 rollbacks, 60 inside Rest. The initial capture had overlapping windows.
