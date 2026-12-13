# Choose a trained Solo teammate

Status: resolved
Blocked by: 03

## Acceptance checks

Let the Solo player opt into a supported trained partner with a visible identity, ordinary movement, a choice of fighters and reliable inputs. Preserve the setting through retries and reselect. Test the partner and trained rivals together.

## Comments

- `make -j2 test test-pads test-classic-room` passed with 141 Python tests. Checked the Solo level row with and without models, eligible fighter cycling, cancel and apply, virtual adapter on port 4, command gating and cache preflight. Model input tests cover observation fields, follower and KO filtering, target changes, repeat polling, stick and trigger ranges, no Start, and reset on retry. Ordinary and paired-room tests abort if the hidden Solo model is requested. Pro teammate Runs have their own personal best, and old career entries remain readable.
- `COOP_TEST_PARTNER=1 COOP_TEST_PRO=1 python3 tools/arena_window.py fight-solo` ran a real Dream Land fight and retry through `make solo ROUTE=first AI=pro PARTNER=pro FIGHT=1`. P1 received virtual keyboard movement. P2 and P4 were separate Falco policies. P3 used Fox. Both sides matched all 7,869 and 5,226 states and confirmed pads. No single-fight credit.
- Inspection found the game was displaying the original CPU labels under trained fighters. The new check on the four replay display-name fields failed on the old build. The native roster also held on to the previous partner coin after a team color echo. Reject those echoes so that the next Rules pick draws directly.
- `SELECT=doubles COOP_TEST_PARTNER=1 python3 tools/arena_window.py reselect` selected Pro Yoshi from the level row and kept the model through a quit, new room and new P1 pick. The interrupted fight's 772 recorded states and inputs matched. `SELECT=doubles COOP_TEST_PARTNER=1 COOP_TEST_PRO=1 python3 tools/arena_window.py fight-solo` passed on `0b4ae85fbde3c13725acf69b`. Two attempts with Yoshi against Fox and Falco, 6,289 and 5,896 matching states and pad inputs. Inspected the P2 coin, label, portrait, names below the three model seats and Team costumes. The native door color can still show red while the heading and fight use green. All exercises use virtual controls, disposable profiles and software rendering on one computer.

- `COOP_TEST_PARTNER=1 SANCTUARY=walk python3 tools/arena_window.py solo` drove P1 through ordinary fights with vanilla rivals at 0%. The first fight earned Stand Together. The players carried 21% and 46% into Rest with three Hearts. P1 picked, undid, picked again and walked through the portal. Fight two started at 0% / 46% with two Hearts. Both clients agreed on 5,399 and 5,620 fight states, all pads and the whole intervening room. The replays had the model only in combat. Both game events were Pro-partner results. No test career was registered.
- On the second loss, two distances changed from 19/27 to 18/28 during a launch near the ledge. The target switch at replay frame 1413 left a gap while the model restarted. Added a failing case in `tests/partner.cpp`, kept a live target while airborne and retained immediate retargeting on a KO. Fed the same post-frame payloads back through the controller. Starts plus restarts fell from ten to seven, with no switch during that final launch. This addresses one source of lost inputs. It does not predict the outcome of a different match.

- Retested `COOP_TEST_PARTNER=1 SANCTUARY=walk python3 tools/arena_window.py solo` on build `30c762585ee47790dfab1de3`. Cleared both fights with the model earning four KOs total. Both sides agreed on 5,162 and 7,096 fight states and the intervening visit. The portal carried 2% and 45% to 0% and 45%. `make test-pads && make test-classic-room && make -s test` passed. Rebuilt both targets, checked the Windows archive and Linux preflight, and saved the two artifacts privately. The single new outcome is not a difficulty benchmark.
