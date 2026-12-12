# Choose a teammate and recover after quitting

Status: resolved

Blocked by: 07

## Acceptance checks

P1 can choose either fighter and the CPU level in Solo. Give clear input feedback and a way back to picks after a local quit. Keep two-human play working.

## Comments

- P1 opens settings with Y before lock-in, edits with the stick or D-pad and applies with A or cancels with B. Local Classic offers the five shared rules. Solo adds fighter and CPU level for P2. Online hosts select the same rules through the invitation. Local character selection repeats while held.
- `make -j4 test test-pads test-classic-room` passed. A simulated port 4 pad picked both fighters and changed the partner to level 8. Holding A after applying never started the fight. Two independent virtual gamepads and the native guest controls also passed.
- `COOP_CAPTURE=1 python3 tools/arena_window.py setup` drove the real game on Xvfb from 7 Easy to 13 Normal, Home mix, Vanilla and Curated items. Both local replays had the chosen partner at level 8 and agreed on every compared input and frame. One confirmation carried 100% and 84% into fight two.
- `COOP_CAPTURE=1 python3 tools/arena_window.py reselect` triggered the same local quit as the initial playtest. No career event was awarded. Confirming reopened both clients, and a changed P1 fighter loaded into a fresh fight. The first automation attempt tapped during graphics startup. Repeated successfully after waiting for a rendered lobby. The new window may need fullscreen again on a physical desktop.
- Xvfb uses keyboard events. A physical pad, hardware display placement after re-entry, and two remote players remain unverified on this build.
- The shared-screen controller test changed 13 Normal to 25 Easy, refused edits after P2 readied and verified that the second seat used identical Hearts, enemy levels and opponents. The final regression run passed all 42 Python tests plus the C++, shell, pad and paired-room checks.
- `COOP_TEST_CLASSIC=1 COOP_CHECK_COMMANDS=1 tools/native/wine.sh native` passed the Linux/Windows practice Run under Wine. Both seats earned the first bonus, disagreed about healing, agreed on P1, carried 0% and 8%, lost fight two, continued it and won. The impaired local link dropped 406 packets across the three attempts. Reported median pings were 81–83 ms with 1,308 rollbacks up to seven frames deep. The replay and score checks passed.
- `make native-preflight` and `PYTHONPATH=tools python3 -m native.check_portable` verified matching build 9983e02de915259037291eec. The previous Linux host and guest are saved locally. Real Internet play with a physical Windows adapter remains open.
