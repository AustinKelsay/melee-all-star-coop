# Sharpen the game on high resolution desktop displays

Status: resolved
Blocked by: 15

## Player outcome
The main menu and combat stay sharp when expanding the window on a 1440p monitor.

## Acceptance checks
Check the visible game scale, preserve software test performance, and compare native-resolution captures at the same window size.

## Comments
- The Linux launcher forced 1x in every visible window, including a 2536 by 1390 embedded desktop game. Baseline capture saved under .local/continuous/sharp16.
- The launcher boundary test first failed because no render scale was supplied. Visible Linux windows now share one scale setting. Normal sessions use 3x, virtual software sessions default to 1x, and the hidden seat stays headless. COOP_RENDER_SCALE=1 restores the old render scale.
- Checked the actual desktop window after a menu-only relaunch. OpenGL reported EFB x3. A second capture showed soft lettering and fine lines below some labels. The font test initially failed on missing HD coverage, then caught bleed from the solid swatch and a negative bearing at the smallest mip level. The 78 pixel font now has padded cells and two filtered mip levels. Saved captures under .local/continuous/sharp16.
- make engine-rooms passed for both seats. Ran the game in an isolated Xvfb window at 2536 by 1390, once with COOP_RENDER_SCALE=1 and once with 3. Verified the actual OpenGL settings and inspected both captures, including small labels. The font rebuild takes effect next launch. Left the active desktop Run uninterrupted.
- make test initially failed nine variants of the same assertion that counted three copies of the old volume argument. Updated the test to check the shared visible scale and volume arguments and hidden mute. Final make -j3 test passed including 348 Python tests. bash -n tools/arena/play.sh and git diff --check passed.
- make native-portable, make native-preflight, make native-kit and tools/native/check-kit.sh passed for build 3fa143a59942852f84a39fa1. No remote match, native Windows launch or Windows render-scale change. The original game textures remain at their supplied resolution.
