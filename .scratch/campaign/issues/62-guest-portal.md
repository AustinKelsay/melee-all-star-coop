# Verify the guest can explore past the portal

Status: resolved

Blocked by: 61

## Acceptance checks

After reading the guide the guest jumps, crosses the portal area and waits while P1 is at the tree. Only the leader can start the next fight. Verify the behavior from both recordings. Check save, shared heal, player slots, confirmed totals and the first named fight with the current Linux and Windows pair.

## Comments

- A new test first failed for missing movement evidence. It checks the guest jumped, waited beyond P1's eventual exit for at least 30 consecutive frames while the host stayed left, then the host crossed. Added negative cases for missing jumps, a short wait, a guest stopping early and no leader exit. All 75 Python tests passed.
- `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 COOP_TEST_MILESTONE=1 tools/native/wine.sh native` passed with Linux and the matching packaged Windows guest under Wine. Both recordings showed 118 frames with P2 past the exit and P1 still at the tree. P2 peaked at y=51.95. No stray votes or advance. Agreed Save carried 13% / 4% and three Hearts. The second visit healed P1 from 37%, carrying 0% / 8% and two Hearts. Cleared Balloon Club. Only the first CPU team started at 300%.
- Both sides agreed on five scenes and three fight codes with 1,669 rollbacks, 55 inside the Sanctuary, peak depth seven frames and 79–82 ms match medians. Rechecked the privately saved `.local/62-verified` using verify_confirmations, verify_native_milestone and verify_scores. Screens are under `dist/Playable-Sanctuary/First-Clear`. Simulated peers and scripted inputs only.
