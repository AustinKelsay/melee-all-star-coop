# Which trained models can actually play doubles?

Type: prototype
Status: resolved
Blocked by: none

## Question

Verify the available policies with a real stock fight and both sets of replays. Distinguish a model drive from a CPU fallback. Identify the next roster candidates and the physical seat constraint.

## Comments

## Answer

Fox, Falco, Marth and Yoshi have 18-frame all-matchup policies in the pinned Windows bundle. The stock engine puts a bot immediately after its owner. This would move Player 2 to the third slot in a two-bot room. Keep the players first, with model inputs owned by a local client and sent over the existing rollback path. Retain ordinary CPU seats for unsupported fighters. Check every encounter against both replays.

- Rechecked both private stock Arena exercises using `PYTHONPATH=tools python3` with `arena_replay.frames` and `final_states` on each client's sole recording. The exploratory Arena test used two scripted players with local bot requests 3 + 0 (Fox and Falco) and 1 + 4 (Marth and Yoshi). The stock CPU-only validator correctly rejects these four pad seats. Both sides logged the respective ONNX filenames and 18-frame delay. All 30,464 and 33,813 post-frame records respectively matched, with both games completed and zero reported desyncs despite rollbacks. Two local clients only. No campaign or human playtest claim.
- The catalog also lists lightweight general policies for Sheik and Luigi, plus a heavier Captain Falcon. No corresponding weights in this bundle. Keep the verified four as the base roster. Never assume that a catalog entry alone means a model is installed.
