# Simplify the launch and room menus

Status: resolved
Blocked by: none

Enter a room or start locally without learning the advanced rules. Choose one rule at a time with a controller and see what the selected value means.

## Acceptance checks

- Home and lobby put the main action first. Direct codes, presets and detailed tuning stay out of the way until requested.
- The guest can inspect settings, the host can edit them, and focus survives live updates.
- Check prompts, movement, sound controls, back navigation and responsive layout in Chromium.

## Comments

- The landing page offers Create Room, Join Room, Solo Run and Couch Co-op. Direct codes open separately. The lobby puts Start Run or Ready Up first, then Mode, Length, Difficulty, Rules and Extras. Rule help follows the selected value and shows the mode default for preset choices.
- Y opens Rules. L/R turns pages inside Rules or Extras. X opens Practice when available. Press B to return to the previous menu. Setup includes an optional WebUSB connection for a Nintendo adapter. It closes the browser handle before Ready or Start, so reconnect in Setup for menu control after a game.
- The initial Chromium test failed on exposed connection controls. Added coverage for each rule, focused help, gamepad navigation, guest permissions, shortcuts, presets, careers, practice, keyboard, live updates, a simulated port-four pad and delayed device release before local launch and online Ready. The adapter test originally failed because the connection control was missing.
- `PYTHONPATH=tools .local/remote-env/bin/python -m unittest discover -s tests -p test_launcher.py` passed 45 tests, including the Chromium checks at 1040×760, 1024×600 and 1280×720 window sizes and isolated local peer checks. Inspected desktop renders of home, host, rules, presets, twists and code entry. At phone widths the desktop UI scrolls vertically. No physical device was claimed or two-machine match attempted.
- `python3 tools/next.py` and `git diff --check` passed.
