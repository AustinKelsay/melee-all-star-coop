# Keep the mode visible and agreed across private invites

Status: resolved
Blocked by: 88

## Acceptance checks

Keep all existing compact Classic specs working. Validate and round-trip Adventure and Roguelike campaign specs on both sides. Display the actual mode on each seat. Never launch mismatched specs. Retain no private codes. Ticket covers code and offline rehearsals only.

## Implementation and checks

- `classic_settings` now accepts Adventure or Roguelike as field ten only after the complete nine-field Classic settings string. Existing 3–9 field strings remain unchanged. A short settings string with a mode, trailing `-classic`, capitalization variants and extra fields remain invalid.
- Private invite parsing and encoding preserve the mode alongside the existing walk and team flags. Both seats print the parsed campaign label and settings. The host's existing full tuple comparison still refuses a reply whose campaign settings differ.
- Diagnostic exports label the campaign from validated settings and recognize screen 7 as Route decision. Reports retain the full validated spec as evidence.
- Tests first failed on the unsupported tenth field and missing Adventure name. The new reply check also failed before extracting the actual host comparison into `matching_reply`. It rejects swaps of campaign, seed, network mode, roster, practice and Sanctuary settings. `PYTHONPATH=tools:tests python3 -m unittest test_native_campaign_modes test_native` passed all 12 tests. Existing Classic checks passed all 7,776 presets in both invite directions.
- Linux and Windows pass the validated settings unchanged. With the integrated campaign and test driver in [90](90-paths.md), `COOP_VIRTUAL=1 COOP_CAPTURE=1 SDL_VIDEODRIVER=x11 COOP_TEST_JOURNEY=adventure SANCTUARY=walk tools/native/wine.sh native` passed using the freshly extracted Windows guest and matching Linux host 0a55aa429c29f3027824cc52. Two fights and the room agreed through a split vote, agreeing on Trial, accepting a heal and 650 rollbacks (27 in Sanctuary). The isolated regional simulation dropped 298 packets. No external network or physical controllers. The guest ran under Wine.
