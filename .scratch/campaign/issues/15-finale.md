# Play an alternate Classic finale

Status: resolved

Blocked by: 09, 11

## Acceptance checks

Explore an optional finale with a distinct challenge in the supported doubles engine. Show what changes before entry. Validate the chosen finale in a real fight, including the results screen and a retry. Keep the elite pair default available.

## Comments

- Added an optional Encore finale. The first named rival starts with two stocks while the other three fighters keep one. This is a provisional difficulty change. The final Sanctuary, loading screen and route preview identify the rival. The usual elite pair, route, challenges and CPU levels stay intact. Both settings and invitations carry the selection. Earlier records use Elite.
- `make -j4 test test-pads test-classic-room` passed. Checked all lengths, unchanged earlier fights, retry and reshuffle. Two simulated seats built the final match with enemy slots in opposite orders. The same fighter got the extra stock. The two seats then lost, continued and cleared the Run.
- The isolated Encore rehearsal starts directly on the last fight with no earlier reports. It is restricted to virtual local practice and cannot earn career progress. Both recordings of the first attempt and retry showed 1, 1, 2, 1 stocks and all four fighters starting at 0%. Confirmed combat and scores agreed. The first harness processes were interrupted. Reconnected only to the disposable displays, checked the recordings and closed their windows.
- The results screen inferred wins from the fight number, which included six skipped fights in a direct finale rehearsal. Fixed the display to use confirmed clears and covered a rehearsal loss, continue and win with an independent test.
- `COOP_CAPTURE=1 python3 tools/arena_window.py setup` passed on a fresh run. Both engines and the two v4 result lines agreed on Home mix, Vanilla AI, Curated items, Themed, Teamwork and Encore. Reviewed the settings and lobby. Earlier versions of the career format still load.
- `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed for 3a2a5aa04727496a59b4e5d6. `COOP_TEST_CLASSIC=1 COOP_TEST_RULES=1 tools/native/wine.sh native-live` passed on this build with independent live inputs, the three new options on both clients, 93 simulated drops, 28 rollbacks and no desyncs. This covered the opening match with a Windows guest under Wine. A physical remote session remains open.
- `COOP_CAPTURE=1 python3 tools/arena_window.py encore` passed end to end on the rebuilt host. Verified both real matches on Final Destination, a continue with the same level 9 pair and matching input, game states and scores. Both the continue and final defeat screens showed 0/7 wins. These scripted players lost twice. An Encore victory is tested with simulated results.
- Added `make test-classic-presets`. All 3,888 combinations passed a HOST and JOIN round trip plus a C++ route preview, cycling seeds 33811, 0 and 4294967295. The sweep checks offer spacing, themed counts, finale and stock labels. It does not simulate combat.
- Final package rehearsal on 3a2a5aa04727496a59b4e5d6 passed with `COOP_TEST_TEAMWORK=1 COOP_TEST_CLASSIC=1 COOP_CHECK_COMMANDS=1 tools/native/wine.sh native`. The Linux host and packaged Windows guest under Wine agreed on Fast Friends, a split vote, healing P1, a loss and a continue. Three recordings per seat matched with 399 simulated drops, 1,134 rollbacks, median ping of 80–82 ms and zero desyncs.
