# Bring the quick playtest guide up to date

Status: resolved

Blocked by: 12, 13, 14, 15

## Acceptance checks

Update the local visual playtest guide with the actual current settings, Sanctuary, goals, themed preview and alternate finale. Give Solo and two-player starters a short path from launch to fight one. Check every command and render the pages for visual review. Keep private material local and leave matchmaking and host settings alone.

## Comments

- Created the three-page quick guide, a 59-second tour with optional English subtitles, four longer recordings and 14 stills on build 3a2a5aa04727496a59b4e5d6. Open `dist/Classic-Showcase/Open-Classic.html` or extract `dist/Classic-Showcase.zip` to view the whole set. The recordings came from the game window on private Xvfb displays. They are silent. No game package, disc image, credentials or raw sessions are included.
- Recorded Solo settings and character select. The separate seven-fight Easy practice Run used seed 33811, Progressive AI, Themed, Teamwork and Encore. Both clients earned Fast Friends, split, healed P1, saved at the next Rest and faced Balloon Club. The finale rehearsal used the last fight on Hard, with a loss, continue and second loss. These are separate excerpts. Neither sequence is a complete Run.
- Checked the paired inputs, frame states and score totals for all five matches using the replay comparators. The recorded votes differ from the headless themed test, which saves first. These recordings carry 0% and 4%, then 0% and 100%. Both replays agree with the visible votes. No remote human or live adapter test.
- Checked `make -n solo`, `make -n classic` and `make -n native-classic LENGTH=7 DIFFICULTY=easy`, plus `make native-preflight` and the portable verifier. Rebuilt using `.local/guide/venv/bin/python tools/classic_guide.py`. Reviewed all three rendered pages, every shot and video contact sheets. Decoded each MP4 with FFmpeg, verified all gallery targets, checked the PDF text bounds and tested the ZIP inventory and checksums.
