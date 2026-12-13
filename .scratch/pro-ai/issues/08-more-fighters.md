# Try additional trained fighters without changing the base roster

Status: claimed
Blocked by: 07

## Acceptance checks

Let both clients check an optional local pack and keep the original four policies usable on their own. Only offer new opponents and partners with checked files. Make the invitation and records identify the chosen opponent roster. Confirm ordinary launches, explicit failures, both solo selectors and real input through fights and retries. Verify that a trained fighter keeps control through a change of form. Check the optional guest path under isolated Wine. Include no model bytes in the guest ZIP.

## Comments

- Added failing checks for an unknown Plus roster, mismatched replies, missing, damaged and extra model files, replacement safety, both selectors, both reaction curves, records, guest packaging and transformations. `make pro-ai-plus MODELS=/path/to/checked/files` installed Luigi and Sheik separately. `make pro-ai-check` passed both caches. Explicit download tests use in-memory fixtures and verify that launching does not fetch anything. The guest can choose a local folder in Models.cmd. No policy files in the ZIP.
- `make -s -j2 test test-pads test-classic-room` passed, including 159 Python tests and the six-fighter Solo partner cycle. The subsequent replay form test passed with `PYTHONPATH=tools:tests python3 -m unittest test_pro_ai.PolicyReplay`. `make -s test-classic-room test-classic-presets test-journey-presets` then exercised both Plus settings and the paired route logic. All 27,216 settings per campaign passed both invitation directions and the route preview. Seed 112 opens with Luigi and Sheik on Battlefield. Seed 1055 reverses the pair on Yoshi's Story. `test_classic_launch` passed all six groups with both Plus example commands.
- Rebuilt Linux and Windows `17082191a104b066b8fe88d8` from the pinned sources. ZIP comparison and isolated Linux preflight passed. Repeated the private inference probe on both compiled host objects, with the actual Windows runtime under isolated Wine. Both light policies took the initial observation. With 24 consecutive Zelda observations after Sheik, both controllers sent two ordinary down-special presses and resumed inference after Sheik came back. Tested the fresh warm-up after changing form. No late answers or step errors when letting the pending jobs finish. Wine reports limited CPU information. These synthetic tests cannot establish playability. Real fights still needed.
