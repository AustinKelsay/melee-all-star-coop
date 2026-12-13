# Keep both Ice Climbers in the trained fighter's view

Status: ready-for-agent
Blocked by: 08

## Acceptance checks

A trained Solo partner that targets the Ice Climbers can see Nana on the same frame as Popo. A trained rival with an Adaptive delay sees both Climbers at the same delay. Never treat a follower as a separate opponent or a second score. Cover a target change, a missing follower, a retry and an ordinary fighter. Check a real encounter in an isolated profile.

## Comments

- Reading the replay path during Plus trials exposed two gaps. The Solo partner drops every follower event and the Adaptive view saves only the main fighter. All six checked policies have inputs for the opponent's Nana. Keep this fix separate from the roster change.
