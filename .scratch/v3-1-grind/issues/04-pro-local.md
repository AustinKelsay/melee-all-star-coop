# Play with Wizzrobe and launch local Windows campaigns

Status: resolved
Blocked by: none

## Acceptance checks

See [Track 4](../plan.md). Verify model integrity, step cost, prewarm parity and Windows local launch and cleanup offline.

## Comments

- The first Wizzrobe microbenchmark averaged 3.90 ms with a 4.22 ms p95. The first end-to-end trial failed because the optional heavy-model speed check left the trained seat without a selectable controller. The campaign uses its verified general imitation policy immediately. The existing host check still governs optional matchup upgrades. Slower PCs may need the four-model pack.
- Ran `make pro-ai-plus MODELS=.local/reference/roster` and `make pro-ai-check` offline. The three additions passed catalog checks. Older two-file Plus installs need to add Falcon before Plus can be used. The default pack still has four fighters.
- Falcon reacts in 21 frames, plus 0–4 frames of opponent history for scaling rivals. Both timings appear for mixed pairs. Falcon can enrage with another Pro. Keeping the previous pool for Enrage draws preserves the seeded itinerary. Compared stage, opponents, level, AI, twist, challenge, path and item theme on both branches against `4c1a503` across 3,456 configurations (three Plus styles, three modes, three lengths, 128 seeds, alternating Enrage-only and full masks). The outputs matched.
- `make bench-pro-ai` passed. Wizzrobe single-step mean 3.805 ms, p95 5.227 ms, max 6.087 ms. End-to-end mean 3.783 ms, p95 4.583 ms. Seven unpaced catch-up frames averaged 25.48 ms. The first act queues work (0.02 ms cold, 0.06 ms warm). The first due input took 171.81 ms cold and 6.20 ms after 171.35 ms of background preparation. Starting immediately while loading took 191.97 ms. All three started exactly one session with hash `3c1e811d26c040a5`. Concurrent requests for three files loaded exactly three sessions. Also checked 15 early exits and five exits during a load with a 35 ms delay. No ORT errors occurred.
- `PATH="$PWD/.local/remote-env/bin:$PATH" make -j4 test test-pads test-desktop-pads test-classic-room` passed with 226 Python tests, no skips, and 932 HUD frames at four resolutions. The focused Windows, launcher routing and model tests passed again after expanding cancellation coverage. Portable guest file checks used an in-memory archive. Actual child processes on Linux covered either exit, cancellation during and after spawn, and a second-seat failure.
- Windows uses a shared 4096-byte controls file, loopback-only Arena seats, separate profiles and logs, one visible game and a silent hidden guest. The visible game assigns adapter ports and XInput slots to local players. P1 uses WASD and F/G/H, P2 arrows and J/K/L. NumPad 0 switches J/K/L to P1 with NumPad 1/2/3 for P2. The default and alternate keyboard layouts passed simulated controller checks.
- Checked eight translation units with the Windows x64 clang-cl flags and SDK in syntax-only mode. Applied and reversed the patch stack on clean pinned files at `c2c3ab1`. Both updated patches are applied in `.local/upstream`. The Windows source cache still has the patches from `4c1a503`. Reverse the old `pro-ai.patch` and `host.patch` there before syncing the new versions. Both old reverse checks passed. No release builds, ZIP refresh, Wine games, physical controller tests, or live rollback sessions were run in this track.

## Benchmark parity

| Policy | Fixed-noise step hash |
| --- | --- |
| Fox | `7a87bc24cc92a845` |
| Marth | `a38732eccabf3785` |
| Yoshi | `b7de4def4fd743a5` |
| Falco, zero or eight items | `a37b4c9944ecf7e5` |
| Luigi | `8132f02d7288c685` |
| Sheik | `bd573442d7d43b43` |
| Captain Falcon | `858132a8ae255365` |

| End-to-end case | Input hash |
| --- | --- |
| Fox | `4503ee33b98dca25` |
| Fox and Falco | `bc4b8c3f66a84125` |
| Double Fox | `c82165ff6cd883e5` |
| Marth, Fox and Falco | `d3fc3d85a4e6e2c5` |
| Captain Falcon | `ae32bd2caf300c65` |
