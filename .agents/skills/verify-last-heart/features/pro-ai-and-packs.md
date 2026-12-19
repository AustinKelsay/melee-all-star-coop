# Pro AI & Model Packs

Players can fight trained Phillip policies (Base 4, Plus 3, and optional RL Boss policies for Captains/Finales/Enrage) and pair with a trained Solo Pro partner, with doubles-aware targeting for both partner and Pro rivals and verified SHA-256 model integrity.

## Sub-features

- `proai.catalog`: Verifies ONNX Runtime and all installed policies against the pinned `catalog.json` hashes.
- `proai.packs`: One-click setup in launcher `Setup` (and `Models.cmd` / `make pro-ai-plus`) for Plus and RL Boss packs with live progress and rollback-safe atomic installs.
- `proai.doubles`: Both Solo Pro partner and Pro AI rivals split targets cleanly in 2v2 instead of double-chasing the same opponent when another target is open.
- `proai.rl_bosses`: Captains, Finales, and Enraged Pro rivals can load installed RL specialist policies cleanly while keeping deterministic matchmaking parity.

## How to get to it (user POV)

- Open `Setup → Game & AI` in the launcher to see installed Pro AI packs and install optional packs with one click.
- In `Rules → Battles → Rivals`, pick Dynamic, Scaling, or Full-Speed Pro AI. Installed RL Bosses activate automatically for eligible matchups when both peers have the pack. Choose a Pro partner under `Rules → Match`.
- On CLI, run `make pro-ai-check`.

## Driving it with Playwright (`verify_harness.py`) and CLI

Preconditions: Isolated launcher running for UI checks; `.local/pro-ai` prepared for local policy checks.

- **Setup UI proof:** Run `.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py drive --run-id "$RUN_ID" --flow setup-and-packs`. Expect `setup.png` and `setup.state.json` showing accurate Pro AI pack counts and install controls.
- **Catalog & pack tests:** Run `make pro-ai-check` and `.local/remote-env/bin/python -m unittest tests/test_pro_ai.py`. Expect exit 0.
- **Doubles targeting & C++ partner/rival tests:** Run `./build/test-partner` (via `make test`). Expect exit 0.

## Gotchas

- `make pro-ai-check` rejects any unexpected `.onnx` file inside `.local/pro-ai/ProAI` not listed in the allowed set for that pack; keep optional packs in their dedicated directories (`.local/pro-ai-plus`, etc.) as managed by `tools/native/pro_ai.py`.
- Changing `tools/arena/pro-ai.patch` or `tools/arena/pro_plan.hpp` requires rebuilding the native host via `tools/arena/build.sh` so live gameplay uses the new binary.
