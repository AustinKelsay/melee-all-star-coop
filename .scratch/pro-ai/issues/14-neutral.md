# Do long periods of standing still indicate a lost controller?

Status: resolved
Blocked by: 12

## Question

A live unassisted rehearsal with two trained rivals produced 204 consecutive Wait frames with one neutral pad on P3. Investigate whether the model produced each input or whether the bridge ever goes silent. Check time corrections and target switches. Fix a reproducible integration problem and verify both platforms if found. Do not override the model's choices or tune the difficulty from this sample.

## Comments

- Adaptive Hard, seed 33811. The Linux Fox controller has two starts, at frames 0 and 633, with the queued inputs retained at 633. Wait was frames 284–487. The Windows Falco controller's longest Wait was 21 frames. Both input streams and the fight receipts matched.

- Built a private Linux executable with a log of successful model steps, raw controller results and delivery frames. Repeated the live-controls test from [12](12-live-inputs.md) against the unmodified Windows ZIP. Kept the executable and trace out of the release. The two clients confirmed the fight and report with 160 rollbacks and 160 dropped packets. All 1,075 sampled steps succeeded. Every one of the 1,057 issued pad decisions matched the queued result including 116 held through timing corrections. While P3 had a stock, the model and replay agreed on active versus neutral for every comparable delivered pad. Maximum Wait in that second fight was 21 frames.
- Reconstructed the first P3 target from the paired post-frames, item stream and timing notices in both recordings, with the real compiled Fox policy and controller timing in a private offline executable. Checked the sampled input mapping against the second fight. The previous fighter actions, selected opponent and item counts agreed on all 495 input steps. All 477 available decisions were byte-equivalent as numeric values to the test log before the end of the stock.
- Replayed the original fight through the long pause and before the first target switch, checking both the unmodified controller and the instrumented copy. All 563 policy steps succeeded. The active or neutral state of all 545 decisions matched the actual recording after the game's input delay. The model issued neutral on all 184 polls within frames 284 through 487, with 20 omitted polls during time correction. Every one of those 204 recorded frames had a neutral pad. Movement resumed exactly on 488.

## Answer

The original long pause came from the sampled policy. No dropped answer was found. Keep its decisions, avoiding additional scripted steering or a balance change. A human should judge the pacing. This is one Fox matchup on Dream Land and does not rule out other stalls.
