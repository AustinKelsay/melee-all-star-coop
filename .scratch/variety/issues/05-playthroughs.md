# Check the new choices from launcher to results

Status: claimed
Blocked by: 04

## Acceptance checks

Use public commands and separate profiles. Exercise captain stocks, healing, votes, menus and synergy against real encounter recordings. Check local Linux, the packaged Windows guest under Wine, recovery copies and play guides. Explicitly separate scripted evidence from human and hardware checks.

## Comments

See the [campaign plan](../spec.md).

- The Solo and couch Adventure Practice runs on seed 33811 cleared both sides of each of the three forks across the two runs. `COOP_TEST_JOURNEY=adventure COOP_TEST_AUDIO=1 COOP_TEST_MENU_RELEASE=1 python3 tools/arena_window.py standard` completed 13 fights, 12 rooms, 3 continues and the next seed. Goals were off, both Summits cleared all damage and the Captain on fight 10 paid two Hearts after two retries. `COOP_CAPTURE=1 python3 tools/arena_window.py fight-captain` also finished both unassisted attempts of a single Hard Classic fight, verifying real selection, changes, sound, the same two-stock leader on both losses and no career award. The reversed rival order is covered by the offline paired test.
- `COOP_TEST_JOURNEY=roguelike COOP_TEST_ELITE=1 COOP_TEST_FORGE=charm COOP_TEST_AUDIO=1 COOP_TEST_MENU_RELEASE=1 python3 tools/arena_window.py boss-solo` finished 7 accelerated fights, 6 rooms and 1 continue. Repeating with `COOP_TEST_FORGE=bell` and `boss-easy` finished on the couch with no continues. The split vote left 2 coins and Shared Heart on both seats. Rescue Bell then activated twice, with the recorded next starts at 55/75 and 75/34. Both campaigns restarted on seed 33812 without old progress.
- The original recap capture showed the Captain payout in place of the evidence for Stand Together. After a failing `build/test-room-hearts` check, the payout is next to the rivals. The goal keeps both the verdict and the supporting measurement. A Cache is paid even before a defeat, a bounty only after a win. Rebuilt the Linux host and Windows ZIP from local inputs. `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` both passed for `50c469f213510a6e89f939e6`.
