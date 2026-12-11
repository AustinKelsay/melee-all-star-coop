# Play The Last Heart with a Windows friend

One Linux computer runs the full campaign. Player two gets its picture and sound in Chrome and sends a controller back over WebRTC. You both choose fighters, play the fights, spend the same Heart and retry. Expect more input delay for P2 than P1. This is a streamed session. The [stock Arena test](friend.md) is a separate way to try native cross-platform play without the campaign.

## Tonight

1. Send your friend only `dist/last-heart-guest.zip`. Have them extract it, open `guest.html` in Chrome and keep the tab open. They need no game, account or Python installation for this mode.
2. Both close Dolphin. Plug in the host's controller before launch. On Windows, leave the adapter in its normal Slippi mode. Release the sticks and triggers, click **Connect GameCube adapter**, select the adapter and check for **GameCube ready**. The guest can use the keyboard if Chrome can't open the adapter.
3. When both players are ready, run this on the prepared Linux computer.

```sh
cd ~/Work/melee-all-star-coop
make remote
```

4. Copy the entire line beginning with `LH1.` and send it privately. Triple-click the terminal line and use Ctrl+Shift+C. P2 pastes it in the guest page, clicks **Create reply** and sends the copied `P2.` line back promptly. Paste the reply into the same terminal with Ctrl+Shift+V and press Enter. Leave the terminal open.
5. Once connected, the game opens automatically. P2 clicks **Enable sound** and can switch to fullscreen. Keep the game and guest tab focused on their respective computers. Test the sticks on the character screen before locking in.

On a pad, use left or right to pick, A to confirm, B to cancel and X to opt into Clean Sweep. For a keyboard, **both computers** use WASD, F to confirm or attack, G for special or back, H for jump or challenge, R for shield, T for grab and 1–4 for C-stick. See [how a Run works](play.md#play-a-run).

For a quick check of the Heart and retry, use `make remote-practice` instead. Fights are automated in this mode. Start a new session for manual combat.

## Connection limits

- Share codes with a trusted friend privately. They contain connection addresses and session details. Google STUN helps each peer discover its address. The session has no matchmaking or TURN relay. Some networks will block a direct connection.
- If the code was truncated, timed out or pairing fails, press Ctrl+C, reload the guest page and start with fresh codes. If both PCs already share a LAN or reachable private VPN, try `make remote LAN=1` and the resulting `LAN.` code. This skips public STUN. The launcher doesn't set up a VPN, open firewall rules or forward ports.
- If the adapter is missing, close programs using it and try again. The page targets a Wii U–mode GameCube adapter identifying as 057e:0337 with WinUSB. Physical Windows hardware still needs testing. A keyboard works without USB permission.
- Only the game's back buffer and audio mix are sent. Keep the game visible and avoid resizing above 3840×2160. The connection indicator measures round-trip network time. Video encode, decode and display add delay.
- Stale pad input clears after 250 ms without samples. Closing the game or losing the guest ends the session. There is no mid-Run reconnect. To retry without disconnecting, both players confirm on the results screen.

## Development and verification

Use the [prepared Linux build](play.md#setup) with the current patch, OpenGL, working SDL audio, Python 3.11 and uv. `make remote-kit` packages the standalone guest. The host targets prepare their own ignored environment on first use. A separate Python process handles WebRTC. The two campaign processes keep their loopback sandbox and receive a temporary shared memory file for the picture, game audio and pad. No Slippi profile enters the game or guest ZIP.

The tests use Chromium, Xvfb, Xauth and the software GL setup from the [window test](play.md#verify-the-window). Run from the repo root.

```sh
make test test-pads remote-kit .local/remote-env/.ready
node tests/adapter.cjs
uv pip install --python .local/remote-env/bin/python playwright==1.66.0 python-xlib==0.33
PYTHONPATH=tools .local/remote-env/bin/python -m remote.check
PYTHONPATH=tools .local/remote-env/bin/python -m remote.check --adapter
tools/remote/regional.sh --practice --adapter
```

The browser opens the actual zipped guest page. The test checks decoded video and audio, then compares both internal replays. The adapter option simulates USB reports in the test browser and ends by dropping the guest channel. The regional test adds delay, jitter and loss to WebRTC in a disposable network namespace. It needs unprivileged user namespaces, iproute2, netem and util-linux. These checks run on one machine and skip public STUN. A real Windows guest and home internet connection remain unverified.
