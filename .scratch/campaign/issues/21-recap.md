# Review a finished Run with your friend

Status: resolved

Blocked by: 12, 14, 15

## Acceptance checks

Add an optional results view showing the actual pairs beaten, goals won and missed, Hearts spent and continues used. Show a clear or a defeat honestly. Distinguish repeated attempts from wins. Let the team retry without opening this view. Verify a short Run and a long Run with a continue.

## Comments

- A local hold on the results screen opens the confirmed fight history. One row per opponent pair, with attempts, goal result and Heart decision. A team loss leaves a goal open for a possible continue. Spending and continues count only after agreement. A split, stale report or duplicate cannot append a row. A new Run clears the page.
- `make -j4 test test-pads test-classic-room` passed. Seven- and 25-fight fixtures include a continue, split votes, duplicate fight reports, healing, rematches, themed opponents, an Encore and reseeding. Linked seats independently reviewed the results. The isolated finale rehearsal only lists the one attempted fight.
- `tools/arena/build.sh`, `make native-portable`, `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` passed on a127696761a330b240e51403.
- `COOP_CAPTURE=1 python3 tools/arena_window.py encore` displayed the first real loss in the two-seat finale rehearsal. Reviewed the capture and exercised confirm, back and navigation while held. Only the explicit confirmation after release consumed a continue. Added a second paired test of guest-only paging, including 25 fights. No remote human or physical controller test.
- The end-to-end Encore check passed. After the second real loss, P2 opened the recap. The only row showed fight seven with two tries, zero wins and one continue. Verified both matching game starts with two stocks for Peach, matching complete replay states and no career writes. Captures remain under ignored dist/Playable-Sanctuary/Recap.
