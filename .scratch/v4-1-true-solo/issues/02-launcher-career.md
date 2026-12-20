# True Solo launcher and Career

Status: resolved
Blocked by: 01

## Player outcome

Start a Solo Run alone, choose scaling or a partner, and share or load the same format from Career.

## Acceptance checks

Verify launcher defaults, doubles compatibility, platform commands, navigation and single-player cards.

## Comments

Implemented on `feat/v4-1-true-solo` at `3a44872`. Changes are unstaged for Neon's audit.

### Launcher and platform behavior

- New preferences start Solo Run at True Solo · Pure 1v1. Existing configurations and favorites without a partner mode infer Pro from `"pro"` and CPU from a level of 1–9. Loading does not rewrite preferences. The default CPU level is 7. A Pro without a matching local model falls back to CPU 7.
- Rules → Match offers None (Solo), CPU and Pro. None exposes Enemy Scaling and fixes character select to the single-fighter campaign grid. CPU exposes the fighter and level. Pro shows the fighter and explains the fixed level or fallback. Pure 1v1 disables Team Attack. Enabled goal sets display as Solo goals. Co-op hides all Solo controls. Mode changes, presets and the daily route keep the Solo choices.
- `to_classic_spec` defaults to the legacy doubles path. Sessions pass the current play kind explicitly. Only Solo with no partner expands through `native.invite.local_settings` to 15 fields. Linux passes `PARTNER=none`, `SOLO_SCALING` and `SELECT=grid` without a CPU argument. Windows sets `COOP_SOLO=1` on both seats and omits team select, game select and partner variables. AI doubles pass an explicit CPU or Pro partner.
- `LHRUN.4` appends a scaling byte to the v3 choices before the mask and seed. The version implies no partner. The launcher rejects these codes outside Solo Run. Co-op retains local Solo preferences on code paste. The guest independently checks incoming launch specs against doubles settings.
- Career uses the v13 format to select the label, Run Code and P1-only stats and text. The compatibility P2 object stays zeroed. Load Seed sends the record mode alongside the configuration, so a Solo run loaded from Couch can switch to Solo. An online host must leave the room to load a Solo record. Legacy CPU levels were never recorded and use 7. Spike 1's explicit CLI partner and scaling arguments remain in place.

### Verification

- Ran `./build/test-partner` separately and `MAKEFLAGS='-o test-partner' PATH="$PWD/.local/remote-env/bin:$PATH" make test`. The phony partner target always recompiles its executable, so the override uses the existing test binary and avoids rebuilding native binaries. All C++ checks, including 2,650 HUD frames, passed along with 325 Python tests, zero failures and zero skips.
- Loaded the launcher modes module from `git show v4.0.0:tools/launcher/modes.py` in memory and compared the working version against it. All 155,520 doubles specs matched across Solo with AI, Couch, Host and Join at three model tiers. All 12,960 Run Codes matched byte for byte and decoded successfully, including 240 v1, 1,200 v2 and 11,520 v3 codes. The matrix varied five presets, three lengths, four difficulties, four partner settings, Team Attack, launch ratio, boss mode and Pro speed.
- Chromium measured its window decoration overhead and asserted actual page sizes of 1040×760, 1024×600, 1280×720 and 1280×800. The DOM tests covered keyboard, simulated GameCube port-four reports, scrolling, contextual help, conditional controls and exact preview and clipboard text. No console errors or clipping in the tested bounds. No new HTML insertion sinks.
- Temporary SQLite tests imported two seven-fight v13 Roguelike clears, removed the log directory and verified persistent records, one fighter credit, single-player highlights, curse, synergy and matching codes. `bwrap --ro-bind / / -- python3 tools/records.py` returned 75 wins, 2 clears and 13 bonus Hearts on the live database.
- Platform tests inspected Linux subprocess arguments and Windows commands, seat scripts and environments. Networking used loopback peers. No live game, physical pad, native Windows run or remote peer was exercised in this spike. No live settings or database writes, distribution builds or commits.

- `python3 tools/next.py` validated the ticket graph and `git diff --check` passed.

### Changed files

- `tools/launcher/config.py`
- `tools/launcher/modes.py`
- `tools/launcher/server.py`
- `tools/launcher/session.py`
- `tools/launcher/ui/index.html`
- `tools/native/windows.py`
- `tools/records.py`
- `tests/launcher_ui.cjs`
- `tests/test_launcher.py`
- `tests/test_records.py`
- `tests/test_windows.py`
- `.scratch/v4-1-true-solo/issues/02-launcher-career.md`
