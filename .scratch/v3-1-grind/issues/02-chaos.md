# Play Classic Chaos, High-% Blitz and Hyper Brawl

Status: resolved
Blocked by: none

## Acceptance checks

See [Track 2](../plan.md). Verify stage draws and forks, CPU fallback, opening and reported damage, combat modifiers, rule selection, invitation and record compatibility, and HUD layouts offline.

## Comments

- Kept Classic Variety as the All-Star default. The launcher and in-game presets include Blitz and Hyper with or without models. The new default All-Star mask is `7f` with Pro and `6f` without. The other presets still start with special fights off. Omitted masks still select the original four twists. Invitations continue to require matching build stamps.
- Chaos uses the same shuffle and fork rules as Variety. Both rival and Solo partner models defer to CPU control on the ten hazard stages. The saved partner choice stays intact for Final Destination and career records. Enrage needs a trained rival before the finale, so it cannot appear on this route.
- Both the live goal meter and the result gate use damage with the Blitz bonus removed. The engine log retains raw replay percentages. The playtest report uses confirmed carryover to measure Heart healing. Hyper multiplies the final team stats after gear and tonics.
- Compared 4,608 configurations against `8e1ca00` across the four older pools, three lengths, three modes, 64 seeds and masks `f` and `1f`. Serialized settings and sampled route fields on both paths matched byte for byte. The initial extended mask test failed on `20` before implementation. All 127 active masks now round-trip.
- `PATH="$PWD/.local/remote-env/bin:$PATH" make -j4 test test-pads test-desktop-pads test-classic-room` passed, including 223 Python tests without skips and 932 HUD frames at four resolutions. Paired seed 8 verified 72% and 40% becoming 12% and 0% at the result gate and a +12% team goal. Seed 33811 kept Fox and Falco on CPU and enabled a trained seat in the finale. The Solo test used the hidden client with a policy loader that aborts if called.
- The direct Node and Chromium launcher test with the Python catalog fixture, Bash syntax and decimal mask boundary checks, `git diff --check` and `python3 tools/next.py` passed. Offline checks used simulated combat reports and controllers. Native gameplay, live rollback and Windows builds remain for the combined verification pass.
