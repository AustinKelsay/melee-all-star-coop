# Play a native cross-platform Run

Status: ready-for-human

Blocked by: 07

## Acceptance checks

Use separate Windows and Linux computers and physical controllers. Verify responsiveness, matched fights, votes, results and rematch in a private session.

## Playtest

1. Follow the [Windows kit setup and private pairing steps](../../../docs/native.md). Record the first failing step if setup or connection fails. Keep all codes with connection addresses private.
2. Start with `make native-host PRACTICE=1`. Confirm one controller per player in the lobby. Try a split vote, agree to heal, reach the result and retry.
3. Reconnect with `make native-host`. Check that both players can move at once with local audio. Try a jump or shield and describe whether it feels late, stalls or snaps back. Compare with your usual local experience.
4. After leaving compare fight signatures in both terminals. Save reports with `make native-report` and `Report.cmd` before starting the next attempt. Record whether each pair matched and any noticeable stalls or corrections. Keep raw logs, replays, account data and disc images private.
