# Mix rivals and telegraph Enrage on Classic Variety

Status: resolved
Blocked by: none

## Player outcome

All-Star players see different CPU styles, can anticipate a trained rival speeding up after a stock loss, and visit two additional classic arenas.

## Acceptance checks

Keep legacy route draws and invite encodings stable. Test seeded mixing, confirmed stock triggers, resets, the stage validator, launcher fallback and the pinned patch stack. Leave native builds and live rollback QA for Wave 3.

## Comments

- Added seeded Dynamic and Dynamic+ styles with independent draws after fork levels are known. Both clients hash the resolved ordinary CPU rule and mark Enrage in the frozen plan. A bare frequency preserves the original four cards. Hex 10 adds Enrage, which alone may share a Captain slot. For shared forks both choices must qualify. The model stays assigned for the fight. The replay sink waits eight frames and requires both leaders in the same confirmed frame with a live Pro. Only the opponent observation offset changes. A separate Solo input hook keeps partner sampling live.
- Stage audit at pinned c2c3ab1 found that Arena uses the general VS setup with teams. The random doubles list has 3, 8, 28, 31 and 32. Explicit picks in slippi_online.cpp require lobby::stage_ok and exclude Fountain of Dreams (2). The wire validator also excludes 21 and 26. Classic Variety adds Yoshi's Island 64 (29) and Kongo Jungle 64 (30) and keeps Final Destination (32) for the finale. The room tests checked outgoing start, plan and apply with two people and two CPUs for every stage. These checks do not establish in-game camera, spawn, recovery or remote rollback behavior. Phillip uses stage code zero on both new picks.
- `make test` passed including all C++ tests and 205 Python tests with three skips in the default interpreter. `make test-pads` passed. `make test-classic-room` passed 41 simulated paired-room cases including corrected predictions, two triggers, the 150-frame cue in the HUD snapshot, seat reversal, continues and Sanctuary. `PYTHONPATH=tools .local/remote-env/bin/python -m unittest discover -s tests` passed all 205 with no skips. Node syntax and simulated checklist rendering passed with and without models, and as a guest.
- Compared 48,384 serialized legacy routes and fork alternatives against 62d18f8 with an offline C++ fixture covering all legacy styles, pools, modes and lengths. Both SHA-256 digests were e6f8dfbba6bb30f012182099bfea832fadb885e1f5e8682dc1c18e6583767ceb.
- Standalone Linux controller test with the local Fox ONNX policy, synthetic observations and fixed noise 0.25, 0.47 and 0.75 passed on both added stage IDs. Generation stayed constant, all 18 queued pads matched byte for byte and all 82 post-warmup answers arrived per case. The first test exited with inference still running and logged ONNX input errors. Waiting for the last queued job before process exit eliminated those errors on all six checks. No game or host binary was rebuilt.
- `git apply --cached --check` passed for each patch independently and in both platform stacks using temporary indexes. Linux compiler syntax-only checks passed for the patched source host, Phillip, Arena, online and draw units. The existing upstream and win-src caches also lack the earlier rules include and reset call. The ignored build/phase4-cache-update.patch was verified against both snapshots, including reverse checks on each platform's full stack in temporary indexes. Apply it only to those existing caches or start from fresh pinned sources. Neither cache was edited.
- Wave 3 still needs both native builds, visual and controller testing, and live rollback QA. Rehearse a Captain stock loss with 7-normal-25-variety-dynamic+-scrambles-captains-classic-elite-classic-mixed:1f on fight 3, and a teammate KO with 7-normal-2-variety-pro-off-shuffle-classic-elite-classic-frequent:10 on fight 5.
