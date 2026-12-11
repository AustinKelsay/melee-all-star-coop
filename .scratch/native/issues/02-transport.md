# Host or join a native game on separate machines

Status: resolved

Blocked by: 01

## Acceptance checks

Launch one complete client with its own controller and audio. Connect both Arena and game traffic privately, with no published test endpoints. Rehearse with separate game sandboxes, measure the link and compare both recordings.

## Comments

- `make test test-pads` passed, including a simulated GameCube adapter driving guest P2 from physical port four. No real adapter or speaker check.
- The first regional practice rehearsal ran two separate game namespaces, exchanged the real invitation and reply, completed both fights and a retry with 179 corrections, matching recordings and scores at 40 ms median ping. The outer shell picked up an in-progress script edit after the test passed. The complete target then passed on the rough profile.
- `make native-live-check` passed. Two independent Linux game clients received 30 and 31 frames of directional input in a normal fight. 78 ms median ping, 148 lost packets, 26 corrections up to seven frames and no reported desyncs. Software rendering and simulated impairment can stall. This is one Linux computer without STUN and with simulated keys.

- `make native-check` passed twice at 78–79 ms median ping and 208 drops in each run. The later run recorded 278 rollback corrections up to seven frames, zero reported desyncs and matching state signatures for all three fights. One client logged 211 stalls in the second fight. Software rendering is uneven. This is synchronization evidence only.
