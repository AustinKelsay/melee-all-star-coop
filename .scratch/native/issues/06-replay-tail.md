# Keep retry recordings consistent through the final rollback

Status: resolved

Blocked by: 05

## Player outcome

Both players can compare the same fight code when a retry ends during a rollback.

## Acceptance checks

- Reproduce a late pending remote input at the last KO. Check replay bookends, final inputs, post-frame fighter states and the confirmed result independently.
- Preserve strict comparison of every recorded fighter state. Verify that a changed confirmed frame still fails the check.
- Re-run the two-client practice test with a Linux host and a packaged Windows guest under simulated latency and loss.

## Comments

The first two fights of a Linux and Wine practice Run matched. On retry one recording marked frames 205–211 pending and the last five post-frame states of P2 differed on frames 207–211. Both clients confirmed the same score and result and reported zero in-game desyncs. This prompted a check of the order of the recording and game report.

## Diagnosis and fix

- The old Linux recording stopped at replay frame 211 with its last bookend finalized only through 204. The guest had finalized 211. On frames 207–211, P2's recorded vertical C-stick and action were 0 and 14 on Linux, versus 1 and 63 on the guest. The five differences affected the action only. Both reported the same stocks, damage and score.
- The pinned game sends Game End for a team KO (method 3) immediately in `record_frame_end`. The original host saved and closed the stream then and ignored subsequent events. The online simulation kept running through its seven-frame rollback window and reported the stable result at online frame 344. The Linux log showed the file was written before the remaining inputs arrived.
- The paired campaign now holds eight replay frames including the current one, replaces entire frames on rollback, discards a superseded end and forwards the final events to scoring and the writer at ReportGame. Gameplay and networking are unchanged. The test verifies that Arena receives exactly one Game End after each stable report. No frames are exempted from the existing fighter-state comparison.
- `make test test-pads native-windows-check` passed. The new C++ test failed against immediate writes, then passed with a late attack, a cancelled KO, a fresh match and a disconnect. A separate Python test verifies that even an action-only difference on the last five frames changes the signature and fails comparison.
- `tools/arena/build.sh` and `make native-portable` rebuilt both clients at `95e92653970fdfa54ca9d6b2`. `PYTHONPATH=tools python3 -m native.check_portable` verified the replacement ZIP with SHA-256 `9fde3cf567e4348f9c35531314965a725fad18b0f493e8ceb217384d7c2445df`.
- `tools/native/wine.sh native` passed with 161 drops, 80–83 ms median ping and 288 rollbacks up to seven frames. Windows replaced one provisional ending in the first fight. Both clients matched across all three recordings, votes, healing, retry, scores and codes. Both new retry recordings matched all 1,296 fighter samples of the original guest, including the five disputed frames. `tools/native/wine.sh native-live` also passed with independent movement, 85 drops and 20 rollbacks.
- A rematch reused the original game route. The delay test therefore arms only once the second recording exists. Holding traffic at input 327 produced a stall before the provisional ending, which the test correctly rejected as insufficient evidence. The final test lets frame 329 (replay frame 206) through and holds subsequent P2 game packets for 800 ms.
- `COOP_LATE_RETRY=1 tools/native/wine.sh native` passed. Linux waited 46 ticks at frame 337, rolled back across the retry KO and replaced its provisional ending. Both recordings had the attack on 207–211 and both final bookends finalized 211. All 1,296 retry fighter states matched the original guest. Median ping was 80–84 ms with 171 packet drops and 285 rollbacks up to seven frames. No reported desyncs.
- These checks used virtual controls and software rendering on one Linux machine. A Windows guest under Wine is still a local test. Physical Windows hardware, adapters and Internet play remain in ticket 04.
- `COOP_LATE_RETRY=1 make native-check` passed with two Linux clients at 78–79 ms median ping, 208 drops and 246 rollbacks up to seven frames. It also replaced the retry ending and retained P2’s attack. Final `make test` passed all C++ suites and 27 Python tests.
