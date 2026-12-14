# Choose special fights and uncover the route together

Status: resolved
Blocked by: none

## Acceptance checks

Preserve legacy seeds and invites. Deal selected modifiers independently of the roster, protect captains and the last two fights, and reset the shared match block before each scene. Reveal the next one, two or three fights in the roster and Sanctuary. Verify the launcher checklist and both sides of an invitation offline.

## Comments

Phase 3 covers offline tests and patch checks. Native builds and controller playtests are deferred.

### Director and compatibility

The final spec field is `occasional`, `mixed` or `frequent`, optionally followed by a colon and a single lowercase hexadecimal mask from 1 to e. Omitting the mask selects all four types. The preceding field identifies the campaign, including `classic` on extended specs. Legacy commands default to Off. The roster and Sanctuary maps use fog on all full Runs. Practice and the diagnostic CLI still expose the selected matchup.

Targets yield to the protected slots and spacing rules. On a Classic Captains route, Mixed fits 2, 4 and 8 specials over 7, 13 and 25 fights. Shuffle and Themed fit 2, 5 and 10. Forks share one twist, so a Captain on either path reserves that slot. The visible local client also sends frequency and mask to the hidden seat. New v6 career records retain those settings in the replay command. Ordinary records keep their previous format.

### Match block

Checked the [pinned ItemKind enum](https://raw.githubusercontent.com/doldecomp/melee/039c4bf4ca33338c35d21901ad19b7ede19d19ad/src/melee/it/forward.h) at the revision in the source port's `prepare_native_sources.py`. Checked the block layout against `slippi_online.cpp`, `mu_replay.c` and the port's `record_start.c` fixture. Frequency at 0x0B is FF for Off and 03 for Scrambles. The big-endian mask at 0x20–0x27 preserves reserved bits 35–63.

| Theme | ItemKind bit numbers in decimal | Mask |
| --- | --- | --- |
| Off | containers 0–3 | FFFFFFF80000000F |
| Poké Ball Frenzy | containers 0–3, Poké Ball 34 | FFFFFFFC0000000F |
| Bob-omb Scramble | containers 0–3, Bob-omb 6, Motion-Sensor Bomb 19 | FFFFFFF80008004F |
| Party Capsules | Capsule 0, Mr. Saturn 7, Heart 8, Tomato 9, Starman 10, Food 18, Bunny Hood 31 | FFFFFFF880040781 |

The host resets all four 0x24-byte records from 0x60 before the scene rules and setup hash. Size at +0x0B resets to 0. Metal at +0x0C clears only bit 0x20. Attack, defense and scale at +0x18, +0x1C and +0x20 reset to big-endian 1.0. Giant follows the first rival's fighter ID across P3/P4 swaps and uses size 2 with 1.5, 1.0 and 1.8. Tiny uses size 1 with 1.0, 0.5 and 0.35 and two stocks on each rival. Metal sets 0x20 on both. These are byte-level checks. Native physics, item drops, visual layout, physical controllers and remote peer play remain for playtesting.

### Verification

- `make test` passed C++, rehearsal and Python discovery. The system interpreter ran 202 tests with three WebRTC skips.
- `make test-pads` passed 32 checks with virtual controls, including the hidden seat preserving the selected mask.
- `PYTHONPATH=tools .local/remote-env/bin/python -m unittest -v tests/test_launcher.py` passed all 9, including two local WebRTC peers changing settings between Runs.
- `PYTHONPATH=tools .local/remote-env/bin/python -m unittest discover -s tests` passed all 202 with no skips.
- `make test-classic-room` passed all 39 simulated room checks. Also exercised seed 42 with Tiny Swarm and Split KOs on fight two. A fallen teammate can still earn a Doubles goal from confirmed hits. Matched the emitted v6 records to the replay command.
- Compared 324 complete CLI route previews with the standalone rehearsal compiled from 1e1e516. All matched byte for byte. Compared 576 launcher summaries across campaigns, lengths, lineups, frequencies and item settings with C++ route counts for seed 42. All matched.
- Node syntax and lobby rendering checks passed for host, guest, Items Off and Special Fights Off. The Linux compiler passed `-fsyntax-only` for the modified HUD and a temporary copy of the patched Slippi translation unit using the existing Ninja flags.
- `git -C .local/upstream apply --cached --check "$PWD/tools/arena/host.patch"` passed against pinned c2c3ab1. Verified the replacement and reverse check in isolated copies of the affected files from both build trees. Neither checkout was modified. No full native builds ran.
- `python3 tools/next.py` and `git diff --check` passed.

### Wave 3 build note

Both existing build caches already have the previous host patch applied. On those caches, reverse the previous host patch before applying the new one. The following sequence was verified on temporary copies. It is unnecessary for a fresh checkout.

```sh
set -e
for tree in .local/upstream .local/win-src; do
    git show 1e1e516:tools/arena/host.patch | git -C "$tree" apply --reverse --check -
    git show 1e1e516:tools/arena/host.patch | git -C "$tree" apply --reverse -
    git -C "$tree" apply --check "$PWD/tools/arena/host.patch"
    git -C "$tree" apply "$PWD/tools/arena/host.patch"
done
```

### Changed files

- [Makefile](../../../Makefile)
- [src/pair.hpp](../../../src/pair.hpp), [src/run.cpp](../../../src/run.cpp), [src/run.hpp](../../../src/run.hpp), [src/setup.hpp](../../../src/setup.hpp)
- [tools/arena/draw.cpp](../../../tools/arena/draw.cpp), [tools/arena/field_preview.hpp](../../../tools/arena/field_preview.hpp), [tools/arena/goal_text.hpp](../../../tools/arena/goal_text.hpp), [tools/arena/host.patch](../../../tools/arena/host.patch), [tools/arena/journey.hpp](../../../tools/arena/journey.hpp), [tools/arena/meadow.hpp](../../../tools/arena/meadow.hpp), [tools/arena/play.cpp](../../../tools/arena/play.cpp), [tools/arena/play.sh](../../../tools/arena/play.sh), [tools/arena/probe.cpp](../../../tools/arena/probe.cpp), [tools/arena/roster_prompt.hpp](../../../tools/arena/roster_prompt.hpp), [tools/arena/route_map.hpp](../../../tools/arena/route_map.hpp), [tools/arena/rules.hpp](../../../tools/arena/rules.hpp), [tools/arena/rules_text.hpp](../../../tools/arena/rules_text.hpp), [tools/arena/sanctuary.hpp](../../../tools/arena/sanctuary.hpp)
- [tools/launcher/modes.py](../../../tools/launcher/modes.py), [tools/launcher/ui/index.html](../../../tools/launcher/ui/index.html)
- [tools/native/invite.py](../../../tools/native/invite.py)
- [tools/records.py](../../../tools/records.py), [tools/rehearse.cpp](../../../tools/rehearse.cpp)
- [tests/classic.cpp](../../../tests/classic.cpp), [tests/classic_room.cpp](../../../tests/classic_room.cpp), [tests/controllers.cpp](../../../tests/controllers.cpp), [tests/map.cpp](../../../tests/map.cpp), [tests/roster_prompt.cpp](../../../tests/roster_prompt.cpp), [tests/rules.cpp](../../../tests/rules.cpp), [tests/test_launcher.py](../../../tests/test_launcher.py), [tests/test_records.py](../../../tests/test_records.py)
- [docs/play.md](../../../docs/play.md), [docs/records.md](../../../docs/records.md)
- This verification ticket
