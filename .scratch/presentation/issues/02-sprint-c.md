# Recognize fighters and hear overlapping Run cues

Status: resolved
Blocked by: none

## Acceptance checks

Show local disc artwork on revealed encounters, results, selection, the Sanctuary and the rival stock panel. Preserve legible fallbacks, hidden encounters and renderer resets. Keep combat free of artwork reads. Mix four bounded cues at the device rate with silent endpoints, respecting the output volume and existing music.

## Comments

Offline presentation, host syntax and controller checks only. Defer full builds and live rollback QA until after visual review.

2026-12-14 — Sprint C. The render thread warms costume-zero stock icons after the disc file table is available and reads portraits only for the VS card. Enrage now uses the stock display even with one stock per rival. The audio device owns four voices. Concurrent game and presentation requests use four atomic slots. Extra requests beyond a full batch are dropped. At capacity, an incoming cue fades out the oldest available voice over 3 ms.

- `make -j4 test test-pads test-classic-room test-desktop-pads` passed. This covered 760 ImGui frames across 960×720, 1280×720, 896×504 and 1152×648, virtual controllers and 41 simulated room cases. Hidden map cards issued zero fighter texture draws. Ready, Enrage, simultaneous Heart and Target Rush feedback and repeated draws were checked against mixed samples. System Python ran 211 tests with five skips.
- `PYTHONPATH=tools .local/remote-env/bin/python -m unittest discover -s tests` passed all 211 tests without skips. The audio and fighter art suites also passed with AddressSanitizer, UndefinedBehaviorSanitizer and leak detection.
- Used the existing host compile flags with `g++ -fsyntax-only` and Windows `clang-cl /Zs` on draw, play, probe and the respective SDL or Windows audio source. Both passed. The upstream Windows audio source emitted three existing warnings. Running `headers.py` twice in an isolated copy reproduced both mixer hooks byte for byte. A temporary Windows source kit contained both headers, matched the invitation digest and contained no game artwork. Changing the copied fighter art header changed the digest.
- Inspected all 26 fighters with the upstream decoder on the local ISO. Sheik has her own stock and shares Zelda's portrait. The offscreen OpenGL render survived device object reset and reproduced the VS crop pixel for pixel after context recreation. The ignored `.local/sprint-c-preview.png` shows four overlays with neutral backgrounds for results and the walking room. No native binary rebuild, Windows or Vulkan runtime test, physical controller or speaker check, or live rollback session was performed.
- `python3 tools/next.py` and `git diff --check` passed.
