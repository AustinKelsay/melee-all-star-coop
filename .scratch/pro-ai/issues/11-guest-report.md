# Keep the guest report in step with the confirmed fights

Status: ready-for-agent
Blocked by: 08

## Acceptance checks

Use combat ordinals for fight codes and scene numbers for recordings. Show the room under its own name and keep its connection statistics. Keep interrupted or unconfirmed games distinct. Retain ordinary reports without a room, the same fight signatures and the allowlist for private data. Check saved recordings and a fresh Windows ZIP under isolated Wine.

## Comments

- The first successful Adaptive and Adaptive+ guest runs include two fights and one Sanctuary visit. Both sessions confirm games 1 and 3 and room 2. `Report.cmd` attaches the second fight's code to room 2 and reports the confirmed second fight as an unconfirmed third fight. Command-line receipts are correct.
