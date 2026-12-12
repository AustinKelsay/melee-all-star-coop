# Inspect the team between battles in the playable Sanctuary

Status: resolved

Blocked by: 58

## Acceptance checks

Keep last-fight and Run totals legible on a held, controller-aware page. Use confirmed scores, protect player identity and exclude starting damage. Test a retry and simultaneous input. No vote, movement, healing or scoring changes just for reading. Check Solo and shared-screen combat.

## Comments

- Added failing tests for last-attempt totals, reordered human ports and a held team page. The confirmed score now keeps both the last fight and the cumulative Run totals in player order. The same masked guide shortcut works from roster and route. X toggles the page while Z is held. Releasing consumes held movement and actions until neutral. The fallback ballot and lobby controls stay separate.
- The first private Solo check revealed a confusing 53% taken next to 52% carryover. The raw damage was 52.68%. Updated the card to display damage to tenths and keep actual carryover as the confirmed whole percentage. Show both choices on disagreement and the cost when healing.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed. Includes held controls on virtual adapter port four, two keyboard seats, retry totals, split ballots and 7,776 preset checks. Linux preflight and Windows ZIP matched a19642779c19ebb6db123f82. All 144 earlier previews matched.
- `COOP_CAPTURE=1 COOP_TEST_STATS=1 SANCTUARY=walk COOP_TEST_DOUBLES=1 COOP_TEST_BOSS=1 python3 tools/arena_window.py setup` passed with virtual Solo input on the revised pair. P1 came back at 100%. P2 dealt 159.66%, took 43.14% and earned One-Two. The card showed 159.7%, 43.1% and a 43% carryover. Opening from the roster and map restored both previous pages. The agreed heal produced 0% / 43% and three Hearts. Checked 16:9 and 4:3.
- `COOP_CAPTURE=1 COOP_TEST_STATS=1 COOP_TEST_WALK_SPLIT=1 COOP_TEST_CLASSIC=1 SANCTUARY=walk python3 tools/arena_window.py practice` passed two Linux clients with P2 viewing the card. The page showed P1 Heal P1 and P2 Save without submitting an action. On the repeated visit the team agreed, spent one Heart and reached fight two at 0% / 8%. No physical or remote human play tested.
