# Decide on a Heart with the next fight in view and keep recovery aim through launch

Status: resolved
Blocked by: none

## Acceptance checks

- Show the next Blitz opening damage on the playable Sanctuary HUD. Reflect healing, undo, split votes and both players without spending anything.
- Put the challenge condition beside its reward. Keep Target Rush, bonuses and exit controls readable.
- Hold the private player's Up-B direction through a slow charge. Release on changed aim, launch, end or stall.
- Check the native game and replay evidence separately from arranged conditions.

## Comments

- Baseline 03acc5d, engine 62041b318f7fd40b692cf572, series-bLM8Z2. Run 2 carried 49% into a 109% Blitz start. Run 1 showed only +1 HEART before Sprint. Both Run 1 scene 7 replays show a neutral stick at frame 2075 just before Fox launched straight up.
- Reproduced the two missing lines in build/test-results before implementing each. The native page now uses the agreed portal preview and the same team_opening calculation as the next battle. Checked solo, doubles, a pending vote, a Captain win reward, a simultaneous Target Rush and an ordinary fight with no bonus.
- Reproduced the early key release and stale final position with PYTHONPATH=tools:tests .local/remote-env/bin/python -m unittest test_mistral_playtest test_mistral_campaign. All 54 focused tests passed after the change, including changed aim and the stalled frame guard. PATH="$PWD/.local/remote-env/bin:$PATH" make -j3 test passed native checks and 421 Python tests.
- Engine 822bfd009169e597807d7b89. Local evidence under .local/playtests/fixes35-90mUVc. Used an isolated X display to feed the original frames 2040 through 2076 to Game.tap at a slow pace. The old controller released and re-pressed left after 1.204 seconds. The new one held continuously for 1.823 seconds and released on launch. This verifies the input, not whether the original distant hit was survivable.
- Ran xvfb-run with the private Solo controller and a scripted run off each side in edge/. No game fixtures in this drill. All three Kongo Jungle Up-B attempts landed. The two recorded inputs matched at every frame with the stick held inward immediately before launches at 93, 258 and 442. The drill ended with a deliberate walk-off to close the replay files.
- Ran bash try.sh in disposable two-client builds with a weakened first rival, 49% carry, two Hearts and Blitz plus Sprint scheduled together. Checked healing and undo in both directions. The save trial launched at 109% against 60%. Healing left one Heart and launched both at 60%. Both replay pairs confirmed the openings. The first fixtures forced Battlefield independently of the stage label, so repeated with the normal stage selection for the screen checks. Inspected 960x540 and 1152x648. After repositioning the window to avoid a clipped capture, verified 800x600 and 1440x810 in screen/desktop-heal. No public matchmaking, remote peers or physical controller check.
- make engine-rooms rebuilt the Linux engine. Its first gate overlapped the visual rehearsals. Pause timed out awaiting a second roster. The outer command stopped partway through Hearts and its child timed out awaiting matching votes. Confirmed all processes had ended before rerunning. make build/last-heart-home confirmed the desktop shell was current.
- make playtest PLAYTEST_ARGS="--checks gate" ran on the rebuilt engine with no concurrent game drills. Session 20261228T083241911080Z passed all seven checks. The two co-op logs matched through a split vote, heal, undo, re-accept and portal exit with P1 at 0%, P2 at 8% and three Hearts. The pause test confirmed the same seed after restart. Reviewed the visual evidence separately.
