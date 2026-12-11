# Prepare private host and guest play

Status: resolved

Blocked by: 04

## Acceptance checks

Exercise independent host and guest controls and voting in isolation. Prepare a friend handoff with compatibility checks and no game data. Keep real remote pairing separate.

## Comments

2026-12-11 — The local [host and guest rehearsal](../../../docs/play.md#host-and-guest-rehearsal) uses two foreground clients, separate seat memory and Arena's reliable room channel. It sends each local seat's selection and stage of readiness, with a Run and ballot identifier. Actual Heart confirmations remain separate from menu previews. The focused window receives keyboard input. The one-window game remains the simultaneous local play mode.

- `python3 tools/arena_window.py pair-practice` passed. Two Xvfb windows opted in separately, split then agreed on Heal P1, saw 0% and 8% in the next fight, lost and retried in the same room. Compared both replays, the scores and the new opener. There was no shared input file.
- The same command with `--link regional` passed through the third fight with median pings of 42–46 ms, 14,255 packets sent and 74 drops. Both clients reported zero desyncs. The window waits for confirmed inputs. These measurements do not establish internet performance.
- One scripted victory run exposed an old setup being reused in a headless fixture. Extended the ready gate to all co-op fixtures. All eleven scenarios in `tools/arena/test.sh` passed afterward, including victory twice and both player orders.
- `make test` and `make test-pads` passed. Clang address and undefined behavior sanitizers passed on the menu, score and peer tests.
- `make friend-kit` produced a three-file ZIP. Extracted it and ran both commands against the local reference disc, Linux archive and two pairs of recorded replays. Both sets of fingerprints matched. This is the stock Arena check for the [outstanding remote test](../../platform/issues/01-arena.md). No files were sent, no external pairing was attempted and the machine's network configuration was untouched.
- Final `python3 tools/arena_window.py play` and `python3 tools/arena_window.py practice` passed and both closed cleanly. The unassisted match recorded opposite stick directions for 135 simultaneous frames. A previous Practice shutdown hit a shell parse error when the launcher changed on disk during the test. Ran it again from launch to exit on the finished script.
