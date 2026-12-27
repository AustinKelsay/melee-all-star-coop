"""Private Linux menu bridges. Networking stays in LauncherController."""
import asyncio
import os
import socket
from pathlib import Path
from urllib.parse import urlsplit

from .home import quick_config
from .modes import LABELS, MODES
from .session import LauncherController


def closed_state(error):
    # A server or peer can supply the text. Only export local categories.
    message = str(error).lower()
    if "build" in message or "version" in message:
        return b"closed build"
    if any(word in message for word in ("expired", "not found", "invalid room", "no such", "unknown room")):
        return b"closed code"
    if any(word in message for word in ("full", "already joined", "already has two", "taken")):
        return b"closed full"
    if "disconnect" in message or "partner left" in message:
        return b"closed peer"
    if "timed out" in message or isinstance(error, TimeoutError):
        return b"closed timeout"
    return b"closed service"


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


def room_rules(cfg):
    items = LABELS["items"][cfg["items"]].removesuffix(" Items")
    attack = LABELS["friendly_fire"][cfg["friendly_fire"]]
    launch = LABELS["launch"][cfg["launch"]].split()[-1]
    special = LABELS["special"][cfg["special"]]
    return f"Items {items}    /    Team Attack {attack}    /    {launch}    /    Specials {special}"


class HomeController(LauncherController):
    engine = None

    async def _start_online_game(self, **game):
        # Dedicated clients wait until the desktop releases the USB adapter.
        try:
            if self.engine and (self.engine.root/"embedded").exists():
                self._game_launcher = self.engine.play
            else:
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


def controller():
    virtual = os.environ.get("COOP_VIRTUAL") == "1"
    root = Path(os.environ["LAST_HEART_RECORDS_ROOT"]) if virtual else None
    ctrl = HomeController(records_root=root, prefs_path=root/"prefs.json" if root else None,
                          stun_servers=[] if virtual else None)
    if virtual:
        if urlsplit(ctrl.prefs["signal_url"]).hostname != "127.0.0.1":
            raise ValueError("Private rehearsals require the loopback room server")
        ctrl.prefs["lan"] = True
    return ctrl


async def play_room(parent, role, *args):
    ctrl = controller()
    os.environ["COOP_HOME_PARENT"] = str(int(parent))
    with socket.socket(fileno=os.dup(0)) as channel:
        await room(ctrl, channel, role, *args)


class EngineRoom:
    """The game sees only room_state and sends one command at a time."""
    ctrl = pending = None
    hosting = False

    async def play(self, *, seat, spec, walk, team, gen, send):
        from native import relay
        loop = asyncio.get_running_loop()
        path = self.root/"online"
        done = self.root/"ended"
        done.unlink(missing_ok=True)
        # Flush a previous room before installing this generation's receiver.
        while True:
            try:
                self.pipe.recv(2050)
            except BlockingIOError:
                break
        await loop.sock_sendall(self.pipe, str(seat).encode())
        self.ctrl._relay_receive = relay.forward(self.pipe, send)
        try:
            tmp = path.with_suffix(".tmp")
            tier = self.ctrl.active_boss_tier
            heavy = int(self.ctrl.active_heavy_ok)
            tmp.write_text(f"{seat} {spec} {int(walk)} {tier} {heavy} {gen}\n")
            tmp.replace(self.root/"join")
            while not done.exists():
                await asyncio.sleep(.025)
        finally:
            loop.remove_reader(self.pipe.fileno())
            self.ctrl._relay_receive = None
            (self.root/"join").unlink(missing_ok=True)
            path.unlink(missing_ok=True)
            try:
                await loop.sock_sendall(self.pipe, b"-")
            except (BrokenPipeError, ConnectionRefusedError):
                pass  # Closing the game also closes the sandbox endpoint.
            done.unlink(missing_ok=True)


    async def close(self):
        if self.pending:
            self.pending.cancel()
            await asyncio.gather(self.pending, return_exceptions=True)
            self.pending = None
        if self.ctrl:
            await self.ctrl.disconnect()
            self.ctrl = None

    async def handoff(self):
        # Called only after both local front seats have shut down.
        if self.ctrl and self.ctrl.view == "playing":
            self.ctrl.released.set()
            while self.ctrl.view == "playing":
                await asyncio.sleep(.04)

    async def handle(self, args):
        if args == ["leave"]:
            await self.close()
        elif args in (["ready"], ["cancel"]) and self.ctrl:
            await self.ctrl.set_ready(args == ["ready"])
        elif args and args[0] in ("host", "join"):
            if os.getenv("LAST_HEART_TEST_OFFLINE") == "1":
                raise RuntimeError("Offline playtest cannot open a room")
            await self.close()
            self.hosting = args[0] == "host"
            self.ctrl = controller()
            self.ctrl.engine = self
            self.ctrl.released = asyncio.Event()
            if args[0] == "host" and len(args) in (4, 5):
                self.ctrl.config = quick_config("couch", args[1], int(args[2]), args[3], "team", *args[4:])
                self.pending = asyncio.create_task(self.ctrl.start_host())
            elif len(args) == 2 and len(args[1]) == 4 and args[1].isascii() and args[1].isalnum():
                self.pending = asyncio.create_task(self.ctrl.start_join(code=args[1]))
            else:
                raise ValueError("Bad room request")

    async def watch(self, root):
        self.root = root
        last = None
        command = root / "command"
        while True:
            received = command.exists()
            try:
                if received:
                    await self.handle(command.read_text().split())
                if self.pending and self.pending.done():
                    self.pending.result()
                    self.pending = None
                state = (b"waiting - 0 0 -1 0 Connecting" if self.pending else
                         room_state(self.ctrl) if self.ctrl else last if last and last.startswith(b"closed") else b"idle")
                if state == b"closed":
                    state = closed_state(self.ctrl.error_text)
                    await self.close()
            except (OSError, ValueError, RuntimeError, TimeoutError, KeyError) as error:
                state = closed_state(error)
                await self.close()
            if self.ctrl:
                if not self.pending and self.ctrl.config_rev:
                    state += b"\n" + room_rules(self.ctrl.config).encode()
                state = (b"host " if self.hosting else b"guest ") + state
            if state != last:
                tmp = root / "status.tmp"
                tmp.write_bytes(state)
                tmp.replace(root / "status")
                last = state
            # A retry must never read the previous room's failure after the
            # game observes that its new command has been accepted.
            if received:
                command.unlink()
            await asyncio.sleep(.04)
