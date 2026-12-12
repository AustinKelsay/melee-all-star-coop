# Unlock a new menu sky on the first Classic clear

Status: resolved

Blocked by: 52

## Acceptance checks

Offer a distinct sky for clearing Classic on the eligible host. Preserve existing preferences, support gamepad and keyboard selection, and avoid leaking input or preferences. Verify an isolated relaunch, guests and older saves. No effect on gameplay.

## Comments

- After reproducing the missing third sky, added Sunrise with the existing First clear medal as its only requirement. The gallery cycles only unlocked skies. Save values 0 and 1 still select Starlight and Aurora. Invalid or unavailable preferences fall back to Starlight. Results now distinguish NEW RUN from CONTINUE and show the new cosmetic with First clear.
- `make -j4 test test-pads test-classic-room test-classic-presets` passed, including 62 Python tests, 7,776 invite and route checks and the sky preference cases. 144 existing previews matched. Native preflight and Windows ZIP agreed on 05d7c6070aae65eb6a437028.
- In a temporary Solo project with a generated career, held Q and tapped H twice, confirmed Starlight → Aurora → Sunrise, unchanged fighters and Clean Sweep off, then relaunched with Sunrise restored in 16:9 and 4:3. No actual gamepad used.
- Repeated ticket 51's Boss Duo Wine command on this pair. The packaged guest saw requirements only. One-Two earned a Heart. After a split vote both seats carried 0% / 8% into the second fight. Passed paired replay and input checks at 80–82 ms simulated median ping with 222 dropped packets and 330 rollbacks including 60 in the Sanctuary. This checks the start of a Run on one machine.
- The separate display fixture from ticket 52 showed the Sunrise award, new finale and NEW RUN prompt at both widths. No gameplay or career file used for that result.
