"""A private socket to the Linux menu. Networking stays in LauncherController."""
import asyncio
import os
import socket
from pathlib import Path
from urllib.parse import urlsplit

from .home import quick_config
from .modes import LABELS, MODES
from .session import LauncherController


def room_state(ctrl):
    # The desktop only needs the public code and agreed settings. Never forward
    # the whole controller snapshot, preferences or peer-provided messages.
    cfg = ctrl.config
    live = ctrl.view == "lobby" and ctrl.peer_connected and ctrl.config_rev > 0
    state = "playing" if ctrl.view == "playing" else "lobby" if live else "waiting"
    title = f"{MODES[cfg['mode']]['name']}   /   {cfg['length']} fights   /   {LABELS['difficulty'][cfg['difficulty']]}"
    if ctrl.view == "home":
        return b"closed"
    code = ctrl.room_code if not ctrl.peer_connected else ""
    if len(code) != 4 or not code.isascii() or not code.isalnum():
        code = "-"
    ping = ctrl.rtt_ms if ctrl.rtt_ms is not None else -1
    return f"{state} {code} {int(ctrl.host_ready)} {int(ctrl.guest_ready)} {ping} {int(bool(ctrl.error_text))} {title}".encode()


class HomeController(LauncherController):
    async def _start_online_game(self, **game):
        # Do not race the desktop for the USB adapter when both players ready.
        try:
            await asyncio.wait_for(self.released.wait(), 5)
            await super()._start_online_game(**game)
        finally:
            self.released.clear()


async def room(ctrl, channel, role, *args):
    loop = asyncio.get_running_loop()
    channel.setblocking(False)
    ctrl.released = asyncio.Event()
    changes = ctrl.subscribe()
    command = changed = None
    try:
        if role == "host":
            mode, length, difficulty = args
            ctrl.config = quick_config("couch", mode, int(length), difficulty, "team")
            await ctrl.start_host()
        else:
            await ctrl.start_join(code=args[0])
        last = None
        while True:
            state = room_state(ctrl)
            if state != last:
                await loop.sock_sendall(channel, state)
                last = state
            if state == b"closed":
                break
            if not command:
                command = asyncio.create_task(loop.sock_recv(channel, 32))
            if not changed:
                changed = asyncio.create_task(changes.get())
            done, _ = await asyncio.wait([changed, command], return_when=asyncio.FIRST_COMPLETED)
            if changed in done:
                changed = None
            if command in done:
                key = command.result()
                command = None
                if not key or key == b"leave":
                    break
                if key == b"released" and ctrl.view == "playing":
                    ctrl.released.set()
                elif key in (b"ready", b"cancel") and ctrl.view == "lobby":
                    await ctrl.set_ready(key == b"ready")
    except (BrokenPipeError, ConnectionResetError):
        pass
    finally:
        ctrl.unsubscribe(changes)
        tasks = [t for t in (changed, command) if t]
        for task in tasks:
            task.cancel()
        await asyncio.gather(*tasks, return_exceptions=True)
        await ctrl.disconnect()


async def play_room(parent, role, *args):
    virtual = os.environ.get("COOP_VIRTUAL") == "1"
    root = Path(os.environ["LAST_HEART_RECORDS_ROOT"]) if virtual else None
    ctrl = HomeController(records_root=root, prefs_path=root/"prefs.json" if root else None,
                          stun_servers=[] if virtual else None)
    if virtual:
        if urlsplit(ctrl.prefs["signal_url"]).hostname != "127.0.0.1":
            raise ValueError("Private rehearsals require the loopback room server")
        ctrl.prefs["lan"] = True
    os.environ["COOP_HOME_PARENT"] = str(int(parent))
    with socket.socket(fileno=os.dup(0)) as channel:
        await room(ctrl, channel, role, *args)
