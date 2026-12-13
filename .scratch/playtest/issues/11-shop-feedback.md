# Acknowledge an unaffordable shop purchase

Status: resolved
Blocked by: campaign/99

## Acceptance checks

Confirming a highlighted item the team cannot afford gives immediate local feedback. One response for a fresh press. Holding A, reading the guide and remote inputs must not make extra sounds. Keep coins and votes untouched. An affordable choice still works normally. Exercise the public input path and a real shop with an insufficient balance.

## Comments

Highlighting an expensive item shows the existing price and shortage, but pressing A does not change a vote, selection, prompt or sound. The current cue logic compares only the last two selections and Ready states. Reproduce through controller polling before making changes.
- The new controller assertion in `make test-pads` first failed on a missing response. A fresh local A press on a blocked offer now flashes the exact missing amount and plays one cancel cue. Moving clears it. Neither the feedback nor a repeat while held affects votes, receipts or coins. A guide still consumes a held press.
- `make -j3 test test-pads test-classic-room test-desktop-pads test-journey-presets test-classic-presets` passed, including 7,776 presets per campaign. Repeated the first three targets after adding the audio regression, with 110 Python tests and the C++ suite. Simulated GC port 4 and two virtual SDL pads covered hold, press again and purchase. Two private clients also rejected a purchase on each seat in turn. The other client stayed silent.
- `JOBS=5 tools/arena/build.sh`, `UV_OFFLINE=1 make native-preflight` and `UV_OFFLINE=1 JOBS=4 make native-portable` passed. Pair `d9ee050ed78c401a7f7176b4`. Guest SHA-256 `716ad70b460e7b85de6efd31e524a8a7c85eaf2cb2f990f533b2dddf71c38bcf`.
- `COOP_TEST_JOURNEY=roguelike COOP_TEST_ELITE=1 COOP_TEST_POOR=1 COOP_TEST_AUDIO=1 COOP_TEST_SCOUT=1 python3 tools/arena_window.py boss-easy` passed (play.lz0omt). All seven fights, six rooms, two continues, fresh Run. Checked all six attempts in the captured stereo output against the new detector. Each played one 55 ms, 590 Hz cancel cue. Inspected the one, two and three coin shortages, Save and the next ballot. Repeated in Solo with `boss-solo` (play.NB82PU). The first refusal passed the live audio assertion before a three-coin Tea purchase for both fighters.
- Virtual inputs, assisted matches, disposable displays and profiles. These checks measure the recorded audio and local clients only. Physical controller and speaker feel, separate machines and a Windows device remain open.
