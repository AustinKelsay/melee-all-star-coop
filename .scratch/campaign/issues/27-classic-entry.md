# Enter the playable Sanctuary from the normal Classic launch

Status: resolved

Blocked by: 24, 25, 26

## Acceptance checks

A player using the normal Solo, shared or native Classic command should reach the in-game room they asked for. Retain an explicit menu fallback and old invite parsing. Keep the two-fight rehearsal unchanged. Check opt-out and default launches and update the short guide with current controls and captures.

## Comments

Prioritize the owner's correction to the default Classic experience before further cosmetics. Ticket 16 remains reserved for the morning.

- Made the playable stage the default for `make solo`, `make classic` and `make native-classic`. Host invites carry the selection. Add `SANCTUARY=menu` for the earlier ballot. Existing invitations without the option remain valid on matching builds. No desktop launcher or machine configuration changed. The two-fight rehearsal stays separate.
- The new dry-run test originally showed the Solo command omitted the room. It now checks all three make targets, explicit opt-outs and the unchanged rehearsal. `make -j3 test test-pads test-classic-room test-classic-presets` passed, including 49 Python tests and 3,888 settings combinations. The archived legacy ballot build remains available.
- Rebuilt the local three-page guide with `.local/guide/venv/bin/python tools/classic_guide.py`. The Sanctuary page uses screenshots of the Windows guest, the shared Heart proposal and the physical portal. Rendered the page and inspected its controls and layout. Previous guide retained privately.
- `COOP_TEST_DEFAULT_ROOM=1 COOP_TEST_CLASSIC=1 COOP_CAPTURE=1 python3 tools/arena_window.py practice` passed without any room override. Both isolated clients loaded the stage, registered movement, handled two matching votes and loaded the expected second fight with the right damage. No real controller or remote player.
