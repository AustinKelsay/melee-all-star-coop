# Play and verify challenge rewards across computers

Status: resolved

Blocked by: 05

## Acceptance checks

Package the updated guest and verify one genuine confirmed reward, immediate spend, split ballot, wipe and continue using the native room. Preserve the previous Classic build. Document local, simulated and physical testing separately.

## Comments

- Preserved the pre-challenge host and guest with `make native-classic-original` and `dist/Last-Heart-Windows-2ac9dd1.zip`. The saved host passed preflight. New `tools/arena/build.sh` and `make native-portable` built revision `f570b9573d03f333c3568743`. Windows ZIP SHA-256 is `29f61067ee7c4d1d38c951f91fcf192927ecabd2490d350651b61d9389ba2b8d`.
- `make test test-classic-room test-pads native-windows-check` passed. In an additional two-process test the seats disagreed only about payout. Both interrupted without credit or advancement. The original `tools/arena/test.sh .local/disc.iso duo` still passed.
- `tools/arena/challenges.sh` passed six opening fights on paired Linux clients with real CPU opponents at 300% and scripted teammates. Both recorded matching states. All four types paid correctly, including both Guard targets. Quick Clear missed on a 5,533-frame win. Neither client gained a Heart.
- Repeated the separate 13-normal-42 transition check with a local test-only executable that injects 0% wins after real fights. Both clients gave three bonuses, missed Quick Clear and reached the finale with six Hearts. The 13 pairs matched over 106,612 recorded player states. The shipped builds have no injected wins.
- `COOP_TEST_CLASSIC=1 COOP_CHECK_COMMANDS=1 tools/native/wine.sh native` passed using the packaged Windows ZIP under Wine and a Linux host on one computer. Both confirmed Stand Together, recorded four Hearts through a split vote, then spent one to heal P1. After a wipe both repeated fight two with three Hearts. All three fight codes, scores and replays matched. The impaired test link showed 448 drops, median pings of 80–83 ms, 1,308 rollbacks up to seven frames and zero reported desyncs. Software rendering produced 5,247 guest stalls. The guest reported a disconnect when the harness closed the host.
- Built the local `dist/Classic-Challenges.pdf` field card from the captured Rest screen. Checked the rendered text and layout and ran `qpdf --check`.
- `COOP_TEST_CLASSIC=1 tools/native/wine.sh native-live` passed against the packaged guest, including player movement on 19 and 28 recorded frames, 87 dropped packets, median pings of 80–82 ms and 19 rollbacks. Both machines agreed on the missed goal and kept the starting three Hearts after a wipe. This used keyboard input in disposable displays.
- `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed. The new package rejects older invitations. Real Internet reachability, physical controllers, sound, latency and whether the extra Hearts make Classic too easy remain for the [two-computer playtest](../../native/issues/04-live.md).
- `COOP_TEST_CLASSIC=1 python3 tools/arena_window.py practice` drove the final shared-screen build through the continue. The driver process exited with status 143 during the rematch. Both clients continued on their private display. Reattached to that test display, waited for both game reports, ran the same replay, challenge and score assertions on all three games and closed the game. All checks passed. An earlier shared-screen practice run finished automatically.
