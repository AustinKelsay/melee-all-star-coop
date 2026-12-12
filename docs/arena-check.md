# Arena playtest

**The stock release passed one local 2v2.** A [private test host](local-transition.md) also passed two fights in one room on one computer. The [Arena ticket](../.scratch/platform/issues/01-arena.md) still needs two people on separate computers.

## Baseline

The [Melee Unlocked README](https://github.com/Hero88go/melee-unlocked/blob/main/README.md#features) describes a Direct Arena with two humans automatically teamed against two bots. This is a feature of that project. The ordinary Slippi Teams queue is separate.

Start with [v1.0.70](https://github.com/Hero88go/melee-unlocked/releases/tag/v1.0.70), which lists a Linux build. Record the version actually running on each computer. The project's descriptions of AI in other modes do not establish online doubles support for trained bots.

## Repeat the Linux smoke test

On x86-64 Arch Linux use Bash, Python 3, Bubblewrap, coreutils and the verified release above. Place the downloaded Linux archive at `.local/arena/linux.tar.gz` and extract it once from the repo root.

```sh
(cd .local/arena && echo '180196fcfa829ce67ac28b1801d529e9b06923223926a94fef86dda8b27d5c44  linux.tar.gz' | sha256sum -c - && tar -xzf linux.tar.gz --no-same-owner)
tools/arena-smoke.sh /absolute/path/to/disc.iso
```

The script runs two headless clients in a private loopback namespace without account files, external network or USB devices. It mounts the disc and release read-only. Both player slots use scripted movement to end the fight quickly. Each client writes logs and replays under a fresh ignored directory. To recheck those logs, run `python3 tools/check-arena.py .local/arena/run.NAME` with the printed directory.

A pass covers the initial team assignments, match identity, winner, frame count and zero reported desyncs. This mode uses the engine's stock defaults and bypasses interactive menus. The script also prints the host's response to a second pair of CPU requests. A refusal here means the test command could not add another bot to an occupied slot. Use the menu to edit the existing bot in the remote test.

## Check Doubles goals in isolation

After building the local host, use `tools/arena/challenges.sh .local/disc.iso doubles` to check all four Hard openers. The same scripted play earns One-Two and misses the three attack-credit goals. For a longer check, run `python3 tools/arena_window.py doubles`. This starts a disposable shared-screen Standard Practice on seed 33811. It plays through the portal, spends available Hearts and compares both recordings with the four result messages. Use `python3 tools/full_classic.py PATH` to recheck the finished session.

Use `SANCTUARY=walk COOP_TEST_DOUBLES=1 python3 tools/arena_window.py setup` for the Solo menu and moving CPU partner. With a matching Windows package and the isolated Wine profile, check both outcomes through the invitation flow.

```sh
SANCTUARY=walk COOP_TEST_CLASSIC=1 COOP_TEST_DOUBLES=1 COOP_TEST_WALK_SPLIT=1 tools/native/wine.sh native
SANCTUARY=walk COOP_TEST_CLASSIC=1 COOP_TEST_DOUBLES=split tools/native/wine.sh native
```

The first check earns a Heart and splits a vote. The second misses Split KOs. Both compare the result to the replay, heal P1 and check the next start. Add `COOP_CAPTURE=1` to any window check for local screenshots. These are scripted checks on one computer. They do not write career records.

## Remote test

1. Use the unmodified [v1.0.70 release](https://github.com/Hero88go/melee-unlocked/releases/tag/v1.0.70) on two separate computers, at least one on Linux, with matching builds and each player's own NTSC 1.02 game image. Use isolated directories. Leave the regular Slippi install and controller settings alone.
2. In Melee Unlocked, open Slippi → Direct → Arena and pair privately with the other player. Each player presses Y and selects a 20XX bot under Rules → Your bot. Once all four slots are filled, set Match → Doubles. Follow the [Windows and Linux guide](friend.md).
3. Check that the humans are teammates and both bots act. Finish a fight normally. Compare the winner and survivors on both screens.
4. Stay in the room. Each player edits their existing bot under Rules → Your bot. Confirm the new opponents on both screens and finish another fight. Record every menu action or rejoin required. Check for swapped sides, frozen bots and disagreements.
5. Repeat with the other player opening the room. A clean pass requires matching results in both orders without reconnecting or a desync.

Damage resetting in this baseline is expected. Testing custom starting damage belongs to the [transition check](../.scratch/platform/issues/02-transition.md).

## Evidence

Append a sanitized summary to the [Arena ticket](../.scratch/platform/issues/01-arena.md). Keep connect codes, credentials, raw logs and game data out of Git.

| Attempt | Builds and OS | Teams in both fights | Results agree | Stayed connected | First issue or manual step |
| --- | --- | --- | --- | --- | --- |
| A opens | | | | | |
| B opens | | | | | |

If a second peer is unavailable, keep the remote test open. If Arena fails, first check the same project's private YouGame Friends room with CPU slots. Apply the same criteria.
