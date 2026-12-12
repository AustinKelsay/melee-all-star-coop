# Choose a Boss Duo finale with two stocks per rival

Status: resolved

Blocked by: 50

## Acceptance checks

Offer Boss Duo in local settings and invitations. Preserve Elite, Encore and all earlier route decisions. Preview the stocks in the route, Rest, loading and retry screens. Verify both CPU slot orders, carryover, zeroed retries, rewards and real combat on a separate display.

## Comments

- Tuning proposal in `FINALE=boss`. Same stage, level and final pair, with two stocks apiece. Earlier route draws and challenge bonuses are unchanged. The existing engine sets stocks per opponent before room setup is hashed. The finale enum replaces the per-fight Encore flag. Existing invitation strings and record field values keep their meanings.
- First saw failures for the missing Boss Duo setting, invite validation, preview and replay identification. `make -j4 test test-pads test-classic-room test-classic-presets` passed, including both slot orders, retries, full clear in the two-seat harness and 7,776 invitation/preview presets. A later Python run passed 61 tests. All 144 existing seed previews matched. Native preflight and ZIP checks agreed on 566c56c6c18c8a65a10f2915.
- `COOP_CAPTURE=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py boss` plus a private recorder passed six visits, eight combat attempts and two named teams on seed 33811, Short length, Hard difficulty. The last room showed two x2 rivals and no Hearts. Recorded stock counts were 1/1/2/2 on both attempts. P1/P2 started at 34%/100%, then 0%/0%. The scripted team took two enemy stocks, then three on the retry, and lost both times. This is assisted Practice with 300% CPU starts, no career. `python3 tools/full_classic.py PATH` verified both recordings and the older Short Encore run independently.
- `COOP_CAPTURE=1 COOP_TEST_BOSS=1 COOP_TEST_SCOUT=1 COOP_TEST_GALLERY=1 COOP_TEST_DOUBLES=1 COOP_TEST_CLASSIC=1 COOP_TEST_WALK_SPLIT=1 SANCTUARY=walk tools/native/wine.sh native` showed the Boss Duo preview independently on the guest. Both peers received Boss Duo, cleared the opener, revisited Rest and agreed on the next fight. 330 rollbacks, 63 in Rest. The Windows kit ran under Wine on the same computer, covering selection and early fights only. Both end battles were shared-screen Linux. The silent 47-second local cut decoded end to end with ffmpeg.
