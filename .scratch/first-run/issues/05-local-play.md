# Play a two-person Run in one window

Status: resolved

Blocked by: 01, platform/04

## What to build

Two people can drive the tested local clients from one window, see the same Rest and make individual decisions. Reuse the Arena room link and the existing campaign. Keep remote pairing separate.

## Acceptance checks

- [x] Each player readies independently and controls their own fighter. Normal opponents start at zero damage.
- [x] Both see pre-heal damage, available Hearts and each choice. Holding a button across a screen change cannot vote. A disagreement permits another vote.
- [x] Both see a shared ending and can try again. A quit closes the private pair.
- [x] Exercise the displayed build and the existing headless regression suite. Record which inputs were automated.

## Comments

2026-12-11 — [Play locally](../../../docs/play.md) with `make play`. The working title is The Last Heart. Retry keeps the fighters. Practice runs scripted combat so one person can exercise both sides of the shared vote. The second fight uses a new pair, with no practice damage bonus.

- `make -B test` passed the Run, panel and command-line tests and ten Python tests. Covered button holds, cancel, split votes, repeated ballots, stale events and interruption.
- `make test-pads` passed with two virtual SDL controllers, including P1 unplugging while P2 moves. The test failed before the fix because P2 took both seats on disconnect.
- `python3 tools/arena_window.py play` passed with separate keyboard events under Xvfb. P2 changed fighter and both readied. Both clients recorded one stock and 0% for all four fighters, identical post-frame states and 96 frames of simultaneous opposite stick input in the final check.
- `python3 tools/arena_window.py practice` passed. A scripted win reached Rest at 5% and 8%. Keyboard events split the vote, then healed P1. Both recordings agreed on all 3,825 player frames across the two fights. The second started at 0% and 8%, ended in defeat and both players confirmed retry. The fresh opener in the same room used the first pair again and started both teammates at 0%. Both window tests closed the room cleanly.
- A separate four-fight window session checked two successive disagreements on retry, a third ballot to heal P2 and a second completed Run. Both recordings agreed in each fight. An earlier build had different predicted inputs near a knockout on the hidden client. The local window now waits for confirmed inputs before advancing those frames. Retry waits for Arena to accept the new opponent pair.
- All eleven [headless scenarios](../../../docs/local-transition.md#run-on-the-prepared-machine) passed via `tools/arena/test.sh`, including both host orders, a withheld vote, guest exit, setup mismatch, both heals, Save and victory.
- The final headless regression `tools/arena/test.sh "$MELEE_DISC" duo regional` passed with 49 drops in 10,503 packets and match medians of 42–43 ms. Both fights completed with zero reported desyncs.

These were local tests on one Linux computer. The visible ending exercised was defeat. Victory was exercised by the campaign and headless tests. Physical adapter feel, audio and two people on separate machines still need playtesting. This ticket leaves the [remote baseline](../../platform/issues/01-arena.md) open.
