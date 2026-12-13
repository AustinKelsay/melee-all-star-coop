# Make the next choice clear after Game!

Status: resolved
Blocked by: 73

## Acceptance checks

In Classic, distinguish a continue from a new Run and single-fight practice. Show who still needs to press A and when B is available. Allow local players to withdraw readiness before their partner confirms. Keep separate-computer confirmations final. Preserve costs, last-fight information, trophies and recap. Check both aspect ratios, limited and unlimited continues, a clear and an exhausted Run, Solo, couch and paired controls. Build a matching Linux and Windows pair.

## Comments

The old results repeated the primary action inside two score cards. P1's B could discard the room while ready instead of withdrawing like P2.

- [The scene check](73-flow.md) found the private room has no shared Continue screen. Keep the installed Game! and VS scenes. Classic draws a single scoreboard with a 240 ms entrance, the shared action and each player’s button. The entrance never delays input. Z still opens the recap. The controller prompts follow the available actions on each computer.
- `make -s build/test-setup && build/test-setup` first failed on P1 withdrawing a local vote. B now passes through to the existing unlock path while ready. Releasing and pressing it again can return to character select. Both victory and defeat cases pass. Prompt tests cover pad and keyboard, a CPU, linked seats, one and unlimited continues, exhausted budget, victory and single-fight practice.
- `make -j3 test test-pads test-classic-room test-classic-presets` passed, including 88 Python tests and 7,776 presets. Simulated paired seats checked that a linked confirmation stays final, each computer gets one local confirmation cue and browsing or remote input adds none. No vote protocol or balance changes.
- Recovery host `.local/fallback-9326993` passed preflight. Verified the previous ZIP and compared `dist/Last-Heart-Windows-9326993.zip` byte for byte. `JOBS=5 tools/arena/build.sh`, `UV_OFFLINE=1 JOBS=4 make native-portable`, `UV_OFFLINE=1 make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed. Both current builds report `eab54f27bc3cb97e4d1d9cfa`.
- Ran the following with `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1` on isolated displays and disposable profiles.
- `python3 tools/arena_window.py encore` passed (play.UQaEAW). Reviewed Continue, held recap, P1 ready and withdrawal, P2 ready, the rematch, and Run over in 16:9 and 4:3. Paired recordings confirmed the same extra stock on each attempt.
- `python3 tools/arena_window.py clear` passed (play.mgf1WN). The assisted test jumps to the Elite finale with weakened opponents and no earlier wins. Victory and recap showed the one completed fight. P2 alone waited, then P1 started fight one on seed 33812.
- `SELECT=native COOP_TEST_ROSTER_RULES=1 python3 tools/arena_window.py fight-couch` passed (play.qJByRJ). Real roster inputs and two manual attempts at fight 10, including P1 undo, P2 ready, then P1 re-confirmation. Verified both replays and no career credit.
- `COOP_TEST_SWEEP=1 COOP_TEST_GOAL_RETRY=1 COOP_TEST_CLASSIC=1 COOP_TEST_RULES=1 tools/native/wine.sh native-live` passed with a fresh Windows extraction (native.azv5kud5). Confirming during recap did not vote. Both recordings matched across two fights, one shared continue and zero settled goals. Simulated regional link with 169 drops and 51 rollbacks, deepest seven frames.
- `SELECT=doubles python3 tools/arena_window.py fight-solo` started Boss Duo with the native roster (play.MNdTtx). The driver exited with status 143 during the first fight. Confirmed the private X display, cookie, process and mounted test directory before resuming only that window. Captured both result screens, retried with F, supplied movement and ran `verify_matchup` and `verify_selection` on the recordings. Both attempts matched, including the selected fighters, CPU level, team, costumes, stage, stocks and zero credit. Closed the isolated window.
- Recorded a second clear on the private display (play.SyX7CR). Reviewed the cut from the game's ending to the new scoreboard, recap, P2 Ready and the next intro. A silent excerpt is in `.local/84-results.mp4`. The recorder stopped when its X display closed. Physical controllers, audible playback, Windows hardware and a remote friend remain untested.
