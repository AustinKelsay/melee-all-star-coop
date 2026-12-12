# Validate Boss Duo in Solo settings and through native final results

Status: resolved

Blocked by: 54, 56

## Acceptance checks

Check the live verifier from the opener to the final result after the correction in 54. Verify all recorded encounters and fight receipts. Exercise the Solo selection and preview path through a separate virtual window. Confirm the active Linux build matches the Windows kit and preserve a local fallback. Do not close the separate release or human test tickets.

## Comments

- `COOP_CAPTURE=1 COOP_TEST_NATIVE_RUN=1 tools/native/wine.sh native` passed live through 15 scenes. The original zero-stock diagnostic difference recurred on the two wipes. Both clients matched every post-frame player state and all nine fight codes. `python3 tools/native_run.py PATH` passed independently. All nine codes also matched the first launch. The team cleared six fights and lost to Boss Duo after two earlier continues. The repeated launch simulated 2,144 packet drops at 80–84 ms median ping, 5,850 rollbacks across both seats, 168 in the rooms, maximum seven frames. Packaged Windows guest under Wine with no physical devices or public networking.
- Native preflight, `PYTHONPATH=tools python3 -m native.check_portable`, 144 earlier route snapshots and byte comparisons against the preserved dc2cc50 pair passed on 05d7c6070aae65eb6a437028. No rebuild required since the sky change.
- `COOP_CAPTURE=1 SANCTUARY=walk COOP_TEST_GALLERY=1 COOP_TEST_SCOUT=1 COOP_TEST_BOSS=1 COOP_TEST_DOUBLES=1 python3 tools/arena_window.py setup` passed with virtual keyboard input. The Solo window showed the level 8 partner, 13 fights and the two-stock Boss Duo preview. The CPU partner earned One-Two in 3s. P1 returned at 100%, undid and confirmed the heal, then took the portal. Both recordings showed fight two starting at 0% / 82% with three Hearts remaining. No career or physical controller used.
