# Updater & Windows Kit

Players can check for new releases from the launcher Setup panel, inspect release notes / version status, apply a verified update cleanly without losing preferences or career records, and share an up-to-date `dist/Last-Heart-Windows.zip` with Windows co-op friends.

## Sub-features

- `updater.check`: Checks a configured release manifest / GitHub Releases endpoint (and handles offline or unconfigured endpoints gracefully without errors).
- `updater.apply`: Downloads, verifies SHA-256, and stages/applies a release archive while preserving `.local/` career records and prefs.
- `kit.windows`: `make native-kit` produces `dist/Last-Heart-Windows.zip` with launcher UI, scripts, Windows binaries, and bundled Player Guide.

## How to get to it (user POV)

- Open `Setup` in the launcher and click `Check for Updates` (and `Install Update` when a newer version is available).
- Run `make native-kit` to build `dist/Last-Heart-Windows.zip` for a Windows friend.

## Driving it with Playwright (`verify_harness.py`) and CLI

Preconditions: Isolated launcher running for UI checks; local release fixture server or unit tests for update download/verify.

- **Setup updater panel:** Run `.local/remote-env/bin/python .agents/skills/verify-last-heart/scripts/verify_harness.py drive --run-id "$RUN_ID" --flow setup-and-packs`. Expect the current version and update status controls in `setup.png` and `setup.state.json`.
- **Updater & Windows kit automated tests:** Run `.local/remote-env/bin/python -m unittest tests/test_launcher.py tests/test_windows.py`. Expect exit 0.
- **Package build check:** Run `make native-kit` and verify `dist/Last-Heart-Windows.zip` exists and passes `tools/native/check-kit.sh`.

## Gotchas

- Never point automated update tests at live external GitHub URLs — always test against a local loopback HTTP fixture serving a signed/hashed manifest and archive.
- Confirm both host and guest build versions match (`tools/native/invite.py`) after rebuilding native binaries.
