# The Last Heart | Private Arena test

**Playing the custom campaign with a friend?** Use `Last-Heart-Windows.zip` and `Join.cmd` with a Linux host running `make native-classic`. Follow the [native Classic guide](native.md) for shared Hearts, Teamwork goals and the playable Sanctuary.

This page covers the earlier stock Melee Unlocked 1.0.70 test. Two people face two bots, then rematch against new bots in the same room. Damage resets between fights.

## Windows player

1. Download the Windows ZIP and choose Extract All into a new folder.
   https://github.com/Hero88go/melee-unlocked/releases/download/v1.0.70/MeleeUnlocked-1.0.70-win64.zip
2. Sign in once through Slippi Launcher. Close Dolphin so it releases your GameCube adapter. Leave the adapter in the mode you use for Slippi.
3. Drag your own clean NTSC 1.02 Melee ISO onto MeleeUnlocked.bat in the extracted folder. Allow time for the first launch. If the pad doesn't respond, use F1 > Controls to check it before pairing. The official adapter uses WinUSB.
4. Stay on 1.0.70 for this test. You can skip Python and the optional checks below.

## Linux player

Use the matching linux-x86_64.tar.gz from the same release. Extract separately and run ./MeleeUnlocked with your own clean NTSC 1.02 ISO. Sign in with Slippi Launcher and close Dolphin first.
https://github.com/Hero88go/melee-unlocked/releases/tag/v1.0.70

## Play together

1. In Melee Unlocked, both open Slippi > Direct > Arena and add each other's Slippi connect code privately. Wait until both names appear in one room.
2. Each press Y for Rules. On Your bot, tap left from Off to reach the 20XX choices. Pick 20XX Fox and 20XX Falco, one each. Skip the named Pro AI choices for this test. The Linux build was missing their runtime.
3. Once all four slots are filled, select Match > Doubles and accept the prompt. Check that you're teammates against the two bots. Play to the end and compare the winner and survivors.
4. Stay in the room. Edit Your bot to 20XX Marth and 20XX Sheik, one each. Finish a second game together. Did you stay connected? Did both bots move? Did both screens agree?
5. If possible, repeat with the other player initiating. Note which player the room makes host. If anything fails, record the first failing action and each build version. Keep sign-in files, connect codes, logs, replays and disc images private.

## Optional offline checks

The accompanying scripts use Python 3.9 or newer. Run the command for your machine in the extracted kit folder, replacing the example paths. Use the original downloaded archive. A mismatch means the files differ from the tested references.

    py -3 arena_friend.py setup "C:\Games\melee.iso" --windows "C:\Downloads\MeleeUnlocked-1.0.70-win64.zip"
    python3 arena_friend.py setup "/path/to/disc.iso" --linux "/path/to/linux.tar.gz"

## Compare results

If both computers recorded uncompressed Slippi replays, each player runs this in fight order for each host assignment.

```sh
python3 arena_friend.py results "first.slp" "second.slp"
```

Compare the two short strings with your partner. They cover the recorded leading fighter states by port and frame after rollback. A mismatch warrants investigation. Matching strings alone cannot verify player identity, room continuity or a normal ending. Also compare opponents, survivors, winners and any desync warnings. Only share the printed strings and observations. Keep account files, codes, logs, replays and game images private.
