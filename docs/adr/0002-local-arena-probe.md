---
status: accepted
---

# Test Carryover at the Arena match boundary

For the local feasibility test, link the existing C++ Run into a private host built from [Melee Unlocked v1.0.70](https://github.com/Hero88go/melee-unlocked/tree/c2c3ab14bff5b0c114bfc470fa34e66441959b5b). Load the release game library unchanged. This keeps the experiment small and allows tests against actual gameplay on Linux.

- Use the final stock report for the outcome and its synchronized whole-number damage field for survivors. Reported damage drops the fractional part. An independent replay check compares it to the final recorded percent.
- Map stable test-room member IDs to the two players. A fresh matching game index is required for each report. Feed the Run's chosen damage and one stock per fighter into the match settings **before** Arena compares them. A mismatch stops the experiment.
- Use the same Arena action that edits a bot through the menu. The stock test command tries to add another bot to an occupied slot.
- Scope the changes to the private Arena test mode. The [two-player checks](../local-transition.md#two-player-checks) send one scripted vote per client over the existing Arena room link. Ignore character-select changes during Rest so delayed votes cannot change the next fighters. The older scenarios inject both confirmations locally. Interactive voting, remote identity and live reconnection remain unverified.

A new online service, a modified disc and a customized game library are unnecessary for this test. A production integration still depends on the [remote baseline](../../.scratch/platform/issues/01-arena.md).
