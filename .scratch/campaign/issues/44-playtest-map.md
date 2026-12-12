# Correct the stale Classic playtest directions

Status: resolved

Blocked by: 43

## Acceptance checks

Remove resolved work from the up-next list. Link to the working campaign playtest from the stock instructions, explain the optional Solo choice and confirm it in the current lobby. Verify both halves of the named backup and preserve the separate human and morning gates.

## Comments

- The map still queued tickets 17–23 even though all seven are resolved. Corrected those pointers and linked to the opt-in, current field card, retry check and separate two-person gate. All 51 local document links across the four edited pages resolve. `make -n` checked the Solo and native examples.
- Verified the named fallback in `docs/native.md`. Build 554da1676ba789cd195eb972 matched the saved sources and `make -C .local/fallback-724d2c3 native-preflight` passed. The Linux binary and archived Windows ZIP were byte-identical to the tested current pair. `PYTHONPATH=tools python3 -m native.check_portable` passed.
- `COOP_CAPTURE=1 COOP_TEST_SWEEP=1 SANCTUARY=walk python3 tools/arena_window.py setup` passed on the current Linux build with a private display and profile. Solo used H and showed ON immediately. The CPU won at 97% after P1 fell. After healing at the portal the next fight started at 0% / 97% with two Hearts. The physical controller and remote test are still separate.
