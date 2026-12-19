"""Local checks and a round trip on the same unordered channel the game uses."""
import asyncio
from contextlib import ExitStack
from pathlib import Path
import secrets
import socket
import sys

from arena_friend import DISC, verify
from .relay import routes


def adapter(devices=Path('/sys/bus/usb/devices')):
    """Read device inventory without claiming an adapter or changing drivers."""
    if sys.platform == 'win32':
        import ctypes as c
        try:
            cm = c.windll.cfgmgr32
            size = c.c_ulong()
            # CM_GETIDLIST_FILTER_PRESENT. IDs stay in this process.
            if cm.CM_Get_Device_ID_List_SizeW(c.byref(size), None, 0x100):
                return 'unknown'
            ids = c.create_unicode_buffer(size.value)
            if cm.CM_Get_Device_ID_ListW(None, ids, size.value, 0x100):
                return 'unknown'
            return 'visible' if 'VID_057E&PID_0337' in ids[:].upper() else 'absent'
        except (OSError, AttributeError):
            return 'unknown'
    if not devices.is_dir():
        return 'unknown'
    for vendor in devices.glob('*/idVendor'):
        try:
            if vendor.read_text().strip() == '057e' and vendor.with_name('idProduct').read_text().strip() == '0337':
                return 'visible'
        except OSError:
            continue
    return 'absent'


def check_udp(seat):
    # Each Linux game has a new isolated network namespace. Windows shares
    # its local ports with other applications, so check both ends there.
    ports = [p for pair in routes(seat) for p in pair] if sys.platform == 'win32' else [0]
    with ExitStack() as stack:
        for port in ports:
            sock = stack.enter_context(socket.socket(socket.AF_INET, socket.SOCK_DGRAM))
            sock.bind(('127.0.0.1', port))


def build_stamp(root):
    # Updated portable kits keep their stamp alongside host.exe.
    if sys.platform == 'win32' and (root/'native.version').is_file():
        return root/'native.version'
    return root/'.local/host/native.version'


def local_checks(run, disc, build, setup=None):
    local = run.root/'.local'
    run.mark('build', build=build)
    stamp = build_stamp(run.root)
    if not stamp.is_file() or stamp.read_text().strip() != build:
        raise ValueError('Campaign build mismatch. Check Setup → Updates or rebuild the Linux host.')
    print('Campaign build OK', build, flush=True)
    run.mark('disc')
    if not disc.is_file():
        raise ValueError('Disc missing. Select a clean NTSC 1.02 ISO.')
    verify(disc, DISC, 'Disc')
    print('Disc OK (NTSC 1.02)', flush=True)
    run.mark('runtime')
    if setup:
        setup()
    game = local/'arena/MeleeUnlocked-1.0.70'
    if sys.platform == 'win32':
        required = [game/'melee_source.exe', game/'melee_game.dll']
    else:
        required = [local/'host/port/linux/full/melee_source', game/'melee_game.so']
    if not all(path.is_file() for path in required) or not (game/'Sys').is_dir():
        raise ValueError('Game files missing. Prepare the Linux checkout or extract a fresh Windows ZIP.')
    device = adapter()
    print('GameCube adapter', device, '- confirm the port and move the stick in the lobby. Keyboard works too.', flush=True)
    run.mark('udp', adapter=device)
    try:
        check_udp(int(run.role == 'join'))
    except OSError as error:
        raise ValueError('Local UDP unavailable. Close other campaign sessions and try again.') from error
    run.mark('checked')
    print('Local checks passed. Peer check runs after exchanging invites.', flush=True)


class PeerCheck:
    # Tags outside relay.valid's 0..10 range cannot enter game sockets.
    def __init__(self, send):
        self.send = send
        self.expected = None
        self.echo = asyncio.Event()

    def receive(self, packet):
        if not isinstance(packet, bytes) or len(packet) != 10:
            return False
        if packet.startswith(b'\xff?'):
            self.send(b'\xff!' + packet[2:])
            return True
        if packet == self.expected:
            self.echo.set()
            return True
        return False

    async def measure(self, closed, interval=.6, attempts=8):
        loop = asyncio.get_running_loop()
        for _ in range(attempts):
            if closed.is_set():
                break
            token = secrets.token_bytes(8)
            self.expected = b'\xff!' + token
            start = loop.time()
            self.send(b'\xff?' + token)
            try:
                await asyncio.wait_for(self.echo.wait(), interval)
            except asyncio.TimeoutError:
                continue
            if not closed.is_set():
                return round((loop.time() - start) * 1000)
        raise ValueError('Peer round trip failed. Reconnect with fresh codes.')
