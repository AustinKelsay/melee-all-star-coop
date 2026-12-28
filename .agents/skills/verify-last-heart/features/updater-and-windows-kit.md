# Updater & Windows Kit

Players can check for new releases from the launcher Setup panel, inspect release notes / version status, apply a verified update cleanly without losing preferences or career records, and share an up-to-date `dist/Last-Heart-Windows.zip` with Windows co-op friends.

## Sub-features

- `updater.check`: Checks a configured release manifest / GitHub Releases endpoint (shows a retryable connection error offline and a neutral prompt for an empty URL).
- `updater.apply`: Downloads, verifies SHA-256, and stages/applies a release archive while preserving `.local/` career records and prefs.
- `kit.windows`: `make native-kit` produces `dist/Last-Heart-Windows.zip` with launcher UI, scripts, Windows binaries, and bundled Player Guide.

## How to get to it (user POV)

- Open `Setup → Updates & Tools` from Home. Enter a trusted release URL and choose `Check for Updates`. Review notes, choose `Install Update`, then restart.
- Run `make native-kit` to build `dist/Last-Heart-Windows.zip` for a Windows friend.

## Driving it with Playwright (`verify_harness.py`) and CLI

Preconditions: Isolated launcher running for UI checks; local release fixture server or unit tests for update download/verify.

- **Setup updater panel:** Run `.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py drive --run-id "$RUN_ID" --flow setup-and-packs`. Expect the current version and update status controls in `setup-updates.png`, `setup-available.png` and `setup.state.json`. Require v4.2.0 with an empty URL, then v4.3.0 available from loopback. Unit tests treat v4.0.0, v4.1.0 and v4.2.0 as up to date. The flow clears the fixture URL afterwards. The browser never installs a release into the checkout.
- **Updater & Windows kit automated tests:** Run `PYTHONPATH=tools .local/remote-env/bin/python -m unittest tests/test_launcher.py tests/test_updater.py tests/test_windows.py`. Expect exit 0.
- **Package build check:** Run `make native-kit` and verify `dist/Last-Heart-Windows.zip` exists and passes `tools/native/check-kit.sh`.

## Gotchas

- Never point automated update tests at live external GitHub URLs — always test against a local loopback HTTP fixture serving a manifest and SHA-256-verified archive.
- Confirm both host and guest build versions match (`tools/native/invite.py`) after rebuilding native binaries.
