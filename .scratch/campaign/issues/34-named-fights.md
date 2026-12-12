# Keep the named team visible from scouting to results

Status: resolved

Blocked by: 13, 28, 30, 33

## Acceptance checks

Show the actual level change for a named team, including a boosted level 9. Show the team during the fight with or without a challenge. Keep the game clock, native connection and goal legible. Confirm the name after a win and in history, with losses still shown as losses. Preserve all route data, defaults, coverage, invitations, votes and reward timing. Verify on real game clients and capture both aspect ratios.

## Comments

- Red tests covered the upcoming level increase and missing team after defeat. The route now remembers whether it applied the boost. The review keeps the team from the confirmed encounter. No additional random draw, choice, invitation field or fight rule.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed, including 3,888 presets. The lineup check covered 3,084 seeded comparisons across all lengths and difficulties, including seed 4294967295, full 26-opponent decks, no repeats within a deck, unchanged elite opponents and a true 8 to 9. Re-ran `build/test-recap` with retries of a plain and a named fight, then `build/test-lineup`. Compared 144 before/after `build/rehearse --route` outputs, byte-identical. Host preflight and Windows ZIP check both passed with 2cda2a6f6af409f93a0a2e25.
- Two `COOP_TEST_SCOUT=1 COOP_CAPTURE=1 python3 tools/arena_window.py milestone` rehearsals with a private display recorder. Found a 4:3 collision with the ping text and moved the labels below it. Verified the fix, the simultaneous goal in both aspect ratios, map, preview, 8s / 45s clear and the named defeated roster. Both local replays agree. These are assisted CPU starts in isolated Practice. The 27-second silent clip and screenshots are in ignored dist/Playable-Sanctuary/Team-Fights. The recap data is tested here. The on-screen final recap and native HUD will be inspected in the next integration rehearsal.
