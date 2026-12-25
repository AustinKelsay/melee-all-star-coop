# Host and join a private room from Home

Status: resolved
Blocked by: 03

## Player outcome
Use the existing four-character private rooms and readiness protocol in the same Linux window.

## Acceptance checks
Check both seats on isolated loopback, join corrections, disconnect, ready and a game launch. No public rooms.

## Comments
- `build/test-home` and `build/test-roster-prompt` check room navigation, editing the code, readiness and the guest's hold independently of the host coin.
- `make test-home-online` first exposed a keyboard issue after the guest held G to return. The guest left the room when focus switched. The keyboard now uses Escape to disconnect in the lobby. The rehearsal now requires both players to launch a second Run in that same room.
- The repeat passed on two private Xvfb displays with real Linux hosts and a loopback room server. Used Adventure, guest Ready first, both native rosters, P1 coin down, P2 Back, then a second launch. The test covers room entry and return, not a remote match. Direct codes, advanced configuration and Windows still use the full launcher.
- Final menu check hides missing latency until a sample arrives and identifies your seat and the next screen. Repeated `build/test-home` and `make test-home-online` successfully. `make test-home-window` passed through Solo, Couch, missing-disc recovery, re-entry, focus, resize, local combat and close.
