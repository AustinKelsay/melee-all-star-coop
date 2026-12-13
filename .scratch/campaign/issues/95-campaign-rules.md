# Explain the rules of the selected campaign

Status: resolved
Blocked by: 94

## Acceptance checks

Show accurate, brief Rules descriptions for Classic, Adventure and Roguelike on either roster. Account for the level cap, stages on alternate routes, goal rewards and goals off. Keep the displayed campaign clear when editing and reviewing the rules. Preserve existing choices, routes, defaults and match behavior. Check real previews, controls and both aspect ratios.

## Comments

In the 13-fight Adventure preview with seed 0, Competitive stages can repeat between fights 2 and 4 after a fork. The current panel promises all five stages first. On Very Hard, a named team on a lower branch can be level 8 so that its alternate can be level 9. The panel also says that Goals Off removes every bonus even though a Trial still gives a Heart for winning.

- Reproduced both cases with `build/rehearse --route 13-normal-0-competitive-competitive-off-shuffle-off-elite-adventure` and `build/rehearse --route 7-veryhard-0-curated-competitive-off-themed-classic-elite-adventure`. Changed the shared Rules text and header only. No stage, difficulty, goal or reward behavior changed.
- `make build/test-roster-prompt && build/test-roster-prompt` first failed on the missing mode, then on the stage promise. Both pass along with level, shop, reward, Classic and single-fight examples. An initial native capture repeated the mode on two lines. The final test guards against this and keeps the name when the top line reads Invite rules.
- `JOBS=5 tools/arena/build.sh`, `UV_OFFLINE=1 make native-preflight` and `UV_OFFLINE=1 JOBS=4 make native-portable` passed with matching stamp `15a194ecad4b71d478231178`. `make -j3 test test-pads test-classic-room test-classic-presets` and `make -j2 test-journey-presets test-desktop-pads` passed. This includes 7,776 presets for each campaign.
- Disposable Xvfb displays with `COOP_VIRTUAL=1 SDL_VIDEODRIVER=x11 COOP_CAPTURE=1 SANCTUARY=walk`. `MODE=adventure COOP_TEST_RULE_HINTS=1 python3 tools/arena_window.py solo` passed (play.qtCYjR). Reviewed the grid at 1152 × 648 and 864 × 648. Cancel discarded stage, lineup and goals edits and the original seeded opener was playable with the CPU partner.
- `COOP_TEST_DESKTOP=1 COOP_TEST_MODE=roguelike COOP_TEST_RULE_HINTS=1 python3 tools/arena_window.py reselect` passed (play.ceCL60 and play.sVWJew). Verified a single Roguelike label, the level cap, two bonus coins and the Goals Off explanation on the native roster. Cancel left the opener unchanged. After quitting, a replacement fighter and the same partner started the same seed. These checks used keyboard events on virtual displays.
- `SELECT=doubles COOP_TEST_JOURNEY=adventure COOP_TEST_ROSTER_RULES=1 COOP_TEST_SELECT_LEAVE=1 tools/native/wine.sh native-live` passed (native.fs67xb98). The first test driver was terminated before the roster. Closed only its verified test group, then extracted the ZIP again. On isolated loopback the Linux host and Windows guest under Wine both opened and closed the read-only Rules for Adventure seed 33811. The guest capture showed the fork hint, two Hearts, unlimited continues and Boss Duo. After guest Ready, host exit ended the room with no match or credit. No physical pads, second machine, public connection or speaker test.
