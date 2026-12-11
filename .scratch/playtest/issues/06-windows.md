# Start the stock private test with a Windows guest

Status: resolved

Blocked by: 05

## Acceptance checks

- A Windows player with Slippi and a disc can follow a short handoff without installing Python.
- Both release archives have pinned checks. The Linux player can start the stock release from the prepared repo with a single command.
- Keep the existing offline checker and campaign launcher separate. No profiles, credentials, game files or network configuration in the handoff.

## Comments

2026-12-11 — Prepared the [Windows handoff](../../../docs/friend.md) and a separate stock Linux launch. The remaining [two-machine test](../../platform/issues/01-arena.md) is open.

- Verified the SHA-256 of both v1.0.70 downloads against the upstream release and checked the Windows ZIP's batch file and included instructions. No Windows executable ran here.
- Ran `make arena-online-check` for initial extraction and again for reuse. A wrong image failed before launch. Ran `make arena-online` on a disposable copy under Xvfb inside a Bubblewrap network namespace without a real home, controller or account. The stock window reached its main menu. The first attempt had no X server, so the successful trial mounted the isolated Xvfb socket from outside Bubblewrap.
- Ran `tools/arena-smoke.sh .local/disc.iso`. Two stock Linux processes finished 985 frames, both humans together against 20XX Fox and Falco. Zero desyncs. The add-only script still refused the second pair. Use the Rules menu to edit each bot in the live test.
- A separate isolated trial with `bot:0:0-2,bot:0:1-20,doubles:0` logged a missing libonnxruntime.so on both clients. The stock team check failed. Use 20XX for the first test.
- `make test`, `make test-pads` and `make friend-kit` passed. Extracted the three-file ZIP, ran the packaged setup checks on both archives with the local disc and compared both clients' fingerprints from the same fight. They matched. No live pairing or changes to networking or profiles.
