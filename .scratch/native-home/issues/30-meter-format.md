# Keep a live Solo fight going when the model quotes a damage reading

Status: resolved
Blocked by: none

## Acceptance checks
- Record canonical quoted damage numbers as integers, preserving the original reply.
- Keep the damage range, allowed tactics and other fields strict. Check the real failing frames and run a fresh campaign.

## Comments
- Series cEgvxU. The first two live attempts stopped during combat with correct quoted readings of 25 and 61 against Marth, then 13 and 17 against Ice Climbers.
- A failing regression reproduced both replies. The combat reader now normalizes canonical decimal strings in the range 0–999 and keeps the original reply in decisions.jsonl. Verified both archived replies, rejected malformed values and ran `PATH="$PWD/.local/remote-env/bin:$PATH" make -j3 test`. Native checks and 399 Python tests passed.
- Ran `make playtest PLAYTEST_ARGS="--checks campaign --live --record"` with two local clients. Runs four and five each accepted a quoted meter pair during real combat. Run five (3780025925) reached Game Over after Luigi, Marth and Pikachu, with 14 matching recordings and no timeouts. All seven saved Sanctuary captures and four live visits reported the correct pre-pickup balance. No remote or physical controller test.
- Separate follow-up from runs three and four. A fast KO by Giant Bowser and a fall by Bowser both ended fights before a selected attack reached the replay. The runner still marks these attempts incomplete. The two earlier attempts remain incomplete in the original evidence.
