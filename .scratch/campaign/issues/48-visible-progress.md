# Separate the first trophy from the Doubles counter

Status: resolved

Blocked by: 46

## Acceptance checks

A first-time player earning Teamwork in Doubles can still see 1/2 while voting in Rest. At 2/2, Double Act is clearly new. Verify narrow and wide rooms, local career, guest, Practice and re-vote. Preserve gameplay and records.

## Comments

- The first real trophy screenshots from 46 showed only the announcement in the wide footer and compact stage line. Split the messages, keeping the counter visible during voting. The menu header and loading screen also reserve space for both.
- Build 6dee4fa446aa434fc3467e70 passed the full tests, pads, rooms, presets, 144 prior previews, native preflight and ZIP check. Repeated the private seed 335026 Solo check. The first Run missed One-Two at 19 seconds, then lost fight three. The next earned it at 6 seconds. Verified NEW Teamwork alongside Double Act 1/2 in both 4:3 and wide. The award persisted when the client aborted during controller discovery in the next fight. Track that failure under 49. The 2/2 career was verified on 46 before relocating its label.
- Repeated the Windows guest gallery and split-vote rehearsal from 46 with 227 simulated drops, 327 rollbacks and 61 inside Rest. Both clients agreed on the goal, split, spend and carry. Wine and virtual controls only.
