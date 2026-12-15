# Build a team for the next fight

Status: resolved
Blocked by: none

## Acceptance checks

See [Track 1](../plan.md). Every route length offers combat gear. Confirm purchases, retries, both players' setup bytes, peer evidence and bounded bonus layouts offline.

## Comments

- Kept the two items and Save vote. A separate seeded draw places two distinct relics and one tonic per three shops. The first or second shop pairs a tonic with a premium relic. Six shops cover the complete combat deck. Already owned gear still converts to supplies. Old route, event, Forge and income draws stay intact, while shop stock changes. The stream was chosen to preserve the featured opening shops and the seed 3 final shop.
- Initial offline checks caught the old eight-item limit, a route without combat stock and a 4:3 collision between the portal preview and Clutch Fang. Narrow screens now use a bottom strip. The setup and HUD derive Clutch Fang from opening resources, including the projected Heart vote in walkable Rest. Both peers need matching builds. Decision evidence is 113 bytes or 115 with special fights.
- `make -j4 test test-pads test-desktop-pads test-classic-room` passed. The system Python skipped 10 optional checks. Repeated with `.local/remote-env/bin` first on PATH and passed all 219 Python tests, 30 base C++ test programs, rehearsal, fighter art, 852 headless frames at four sizes, 20 controller scenarios, five desktop pad cases and 41 room cases. Full-build HUD fixtures check label clipping and pairwise overlap, except the intentional VS title shadow.
- Bare `.local/remote-env/bin/python -m unittest discover -s tests` lacked the tools import path. `PYTHONPATH=tools .local/remote-env/bin/python -m unittest discover -s tests` passed 219 tests with no skips. An additional offline replay of the 25-fight seed 33811 fixture matched all 12 purchases and Juggernaut on both ports from fight eight.
- `git diff --check` and `python3 tools/next.py` passed. Offline tests only. Native combat feel, real controllers, live rollback and Windows parity await the combined build and playtest.
