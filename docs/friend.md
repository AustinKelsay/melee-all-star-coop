# The Last Heart · Private Arena check

Use this kit to check that two computers can finish two team fights together in the **unmodified** Melee Unlocked release. Campaign menus, the shared Heart and damage carryover still run locally. This kit contains a guide and offline checks only. It does not install the game or contact a server.

## Before you play

1. Each player needs their own clean NTSC 1.02 image and [Melee Unlocked v1.0.70](https://github.com/Hero88go/melee-unlocked/releases/tag/v1.0.70). Use separate test folders and the release's own setup. Keep your usual Slippi profile untouched.
2. Extract this kit. In that folder, run the following with Python 3.9 or newer, substituting your own paths. Omit the Linux archive argument on another platform and check the version in the release. A checksum difference means this exact build or image has not been tested here.

```sh
python3 arena_friend.py setup "/path/to/disc.iso" --linux "/path/to/linux.tar.gz"
```

## Host and guest

1. The host opens Slippi → Direct → Arena in the stock release. The guest pairs with the host privately through Arena. Exchange codes privately. Both should see the other player in the same room.
2. Choose Doubles under Match. In Rules → Your bot, each player picks one CPU. Keep both humans on one side. Play the first fight to a normal finish.
3. Stay connected. Each player changes their existing CPU to a different opponent and plays again. Starting damage resets in the stock release. Record whether anyone had to leave or reconnect.
4. Swap host and guest and repeat. Stop if a bot freezes or the clients show different results. Record the first failing action and each player's platform and version.

## Compare results

If both computers recorded uncompressed Slippi replays, each player runs this in fight order for each host assignment.

```sh
python3 arena_friend.py results "first.slp" "second.slp"
```

Compare the two short strings with your partner. They cover the recorded leading fighter states by port and frame after rollback. A mismatch warrants investigation. Matching strings alone cannot verify player identity, room continuity or a normal ending. Also compare opponents, survivors, winners and any desync warnings. Only share the printed strings and observations. Keep account files, codes, logs, replays and game images private.
