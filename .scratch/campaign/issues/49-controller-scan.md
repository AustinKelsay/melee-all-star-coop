# Guard concurrent Linux controller scans

Status: resolved

Blocked by: 48

## Acceptance checks

Address the observed abort during joystick enumeration. Check concurrent discovery, keyboard fallback, both seats, reconnects, Solo play and a matched pair. Distinguish a likely race from a proven root cause.

## Comments

- A virtual Solo Run aborted in fight two after One-Two and a P2 heal. The host reported a libc double free and its local crash report symbolized to SDL_NumJoysticks from local_play::poll. No system core or corresponding OOM entry. The installed SDL2 compatibility layer frees its shared joystick list at the start of that call. Three Linux call sites in the binary could overlap, including the upstream half-second worker. Concurrent discovery is a likely cause. There was no recorded trace of the other threads to prove it.
- Added a shared Linux scan mutex around enumeration and device lookup in the campaign and a separately applicable patch for the pinned worker and ImGui. The game and overlay defer new discovery when busy. Connected pads and keyboard input continue. The patch is included in the build fingerprint and developer kit. No SDL installation or system configuration changes.
- The concurrent test failed before the fix because the campaign opened virtual pads during a simulated worker scan. `make -j4 test test-pads test-classic-room test-classic-presets` passed. A second `make test-pads` passed explicit P1 reconnect while P2 retained its device, axis and button. The binary has one shared guard. The patch passes reverse-apply verification. `make native-preflight`, `PYTHONPATH=tools python3 -m native.check_portable` and all 144 saved preview comparisons passed on afcd056f1b02134299f76deb.
- On the revised build the first private Solo attempt lost the opener. The second passed the previous failure point on seed 335026 after a One-Two miss, multiple resizes, a P2 heal and portal exit. Both seats reached frame 1,350 of fight two (previous abort near 1,005) before normal test shutdown. The inputs and combat differed from the failed attempt. One successful run does not exclude recurrence. `COOP_CLASSIC=13-hard-33811-curated-competitive-off-shuffle-doubles tools/arena/test.sh .local/disc.iso classic` passed on the final pair of Linux clients. Both reported 364 frames, 3s / 10s and four Hearts. All rehearsals were scripted locally. Windows passed packaging and pair verification. The cross-platform gameplay pass was on the preceding build. Recheck the Windows kit after the scan change before the morning handoff.
