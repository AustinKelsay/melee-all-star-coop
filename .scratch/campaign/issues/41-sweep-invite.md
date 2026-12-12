# Distinguish a Clean Sweep request from a team agreement

Status: resolved

Blocked by: 40

## Acceptance checks

Show the remaining teammate how to join or skip before readying up. The other seat should see a request, with no instructions for a remote controller. Do not announce the team goal until both opt in. Support withdrawal, a locked decline, local keyboard and controller prompts, and instant Solo opt-in. Check an actual host and packaged guest, including one declining or withdrawing. No changes to readiness or goal rules.

## Comments

- Reproduced the ambiguous one-vote state. Added failing lobby checks before extracting the read-only prompt. A single vote now shows a request, the other player sees their own join and skip controls, and only a mutual opt-in says ON. The CPU follows Solo. No menu packet or readiness changes.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed including keyboard, virtual controller, Solo port 4 and both simulated seats. The Linux build and Windows kit passed preflight and portable checks on 6ce018c7fd0de639a5d4cf2f. All 144 route previews matched.
- `COOP_CAPTURE=1 COOP_TEST_SWEEP=1 COOP_TEST_CLASSIC=1 COOP_TEST_RULES=1 tools/native/wine.sh native-live` passed. Host requested, withdrew, then joined the guest request. Both seats enabled the goal and took distinct live inputs for 31 and 30 frames. Both players fell. The diagnostic text said missed despite 0/0 progress, so follow up with a retry check.
- `COOP_CAPTURE=1 COOP_TEST_SWEEP=skip COOP_CHECK_COMMANDS=1 SANCTUARY=walk COOP_TEST_CLASSIC=1 COOP_TEST_TEAMWORK=1 COOP_TEST_WALK_SPLIT=1 tools/native/wine.sh native` passed. Neither client enabled Clean Sweep after P2 declined. They still earned a Heart, split and healed. There were 222 simulated drops and 326 rollbacks including 63 in Rest. Both rehearsals used the Windows ZIP under Wine with a Linux host, Xvfb, private profiles and isolated loopback. No remote player or physical pad.
