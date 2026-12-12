# Verify all 26 fighters in a Standard game

Status: resolved

Blocked by: 28, 33, 35

## Acceptance checks

Play a 13-fight Themed Classic from fighter select on two local emulated seats with the existing isolated high-damage Practice fixture. Verify all four named duos, both opponents on every stage, full roster coverage without repeats, both players' recorded inputs and results, the twelve portals, any continues and both recap pages. Recheck the saved recordings without launching a window. Keep the short rehearsal working, the shipped clients unchanged and the live Internet test separate.

## Comments

- Introduced independent replay checks for roster coverage, repeated or renamed teams, survivor damage from the last sample of each port, milestone and CPU levels, the four seeded teamwork payouts, and result order. Initial red tests included an early KO that disappears from later frames. Eight altered copies of saved logs were rejected, including repeated payouts, bad damage, missing results and an extra defeat after victory.
- `COOP_TEST_SCOUT=1 COOP_CAPTURE=1 python3 tools/arena_window.py standard` passed on two isolated local clients with Normal seed 33811 and Themed, Teamwork, Elite, Progressive, Curated stages and items. All 26 opposing fighters appeared across 13 wins. The level 8 Charge Shots rematch was identical after the only wipe. Also verified Balloon Club, Secret Identity and level 9 Heavyweights, two met goals, two missed, five Hearts spent, twelve portals and two recap pages. All opponents began at 300% in private Practice, with no career credit. No physical peer or controller.
- `python3 tools/full_classic.py PATH_TO_TEST` passed on both the 26-scene Standard and 14-scene Hard Encore recordings, with the updated goal, AI and survivor checks. Rechecked the native milestone on the current pair too. The gameplay binaries and online invitation format did not change. Inspected the retry prompt and both recap pages, saved in ignored dist/Playable-Sanctuary/Team-Fights.
