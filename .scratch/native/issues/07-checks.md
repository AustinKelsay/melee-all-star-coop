# Check a private session and export safe troubleshooting details

Status: resolved

Blocked by: 06

## Acceptance checks

- Preserve the verified Windows and Linux pair. Check local setup independently and on normal startup. Check the real peer path before the game opens.
- Give both players a short, readable view of connection status, ping, rollback depth and stalls during play. Show actual controller detection before readying.
- Provide one-action local diagnostic export even on setup failures. Never include invitation contents, user paths or unfiltered log text.
- Exercise a packaged guest under Wine, including a complete Run and independent live input. Record the limits of those checks.

## Comments

- Preserved the tested 82aca5b executable, launcher and inputs to its compatibility stamp under ignored `.local/fallback-82aca5b` plus `dist/Last-Heart-Windows-82aca5b.zip`. The fallback host verified the disc and generated a LAN invitation. Independently extracted both ZIPs, verified each against its host and confirmed an old invite fails against the current build.
- `make native-preflight` passed on the prepared Linux host. USB inventory is read without opening an adapter. Confirm the occupied port and movement in the lobby. The WebRTC echo tests the game channel after pairing. No public matchmaking, firewall, router or controller changes.
- `make test test-pads native-windows-check` passed with 34 Python tests, the C++ tests, simulated adapter port four, source kit generation and Windows compilation checks. Covered timeouts, dropped and stale probes, occupied ports, bad disc, stale builds, report redaction and per-fight stat resets.
- `tools/arena/build.sh`, `make windows-host`, `PYTHONPATH=tools python3 -m native.portable` and `PYTHONPATH=tools python3 -m native.check_portable` built revision `87e00fb2c0435242885f7554`. The Windows ZIP SHA-256 is `cae622ec6546f299934db83f23995dfe2f3204141f33faa6af9366c297a536af`.
- The first practice check passed with 157 drops and 284 rollbacks. Inspection of the virtual display showed the first panel overlapped the game's own ping and player marker. Moved it into the wide window's side margin and inspected the rebuilt host during live play.
- `COOP_CHECK_COMMANDS=1 tools/native/wine.sh native-live` passed. Check, Join and Report ran from the packaged Windows guest under Wine. Both players moved independently with 87 drops and 18 rollbacks up to seven frames. The two reports contained the same fight code and zero reported desyncs. The guest reported 725 stalls under software rendering, so do not infer hardware performance.
- `COOP_CHECK_COMMANDS=1 COOP_LATE_RETRY=1 tools/native/wine.sh native` passed after a fresh runtime extraction from the verified pre-staged ZIP. The retry rolled back across the KO and preserved P2’s attack. With 165 dropped packets and 80–83 ms median ping, the pair recorded 279 rollbacks up to seven frames. Compared `make native-report` with the Windows report. All three confirmed fight codes matched and both reported zero desyncs. The harness closed the host after retry, which the guest reported as a disconnect.
- These checks used one Linux machine, Wine, virtual displays, keyboard input and a simulated network. Separate Internet connections, a physical Windows PC, real adapters, audio and responsiveness remain for ticket 04.
