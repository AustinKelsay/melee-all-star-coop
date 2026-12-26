"""Fixed two-seat Arena UDP routes. No network-supplied addresses or port numbers."""
import asyncio
import socket
import sys


def routes(seat):
    # test_link and the ten rotating match slots in slippi_arena.cpp.
    ports = [(44101, 44201)] + [(p, p + 1) for p in range(44300, 44500, 20)]
    return [(p[seat], p[1-seat]) for p in ports]


def valid(packet):
    return isinstance(packet, bytes) and 1 < len(packet) <= 2049 and packet[0] < 11


class Route(asyncio.DatagramProtocol):
    def __init__(self, index, game, send):
        self.tag, self.game, self.send = bytes([index]), ('127.0.0.1', game), send

    def connection_made(self, transport):
        self.transport = transport

    def datagram_received(self, data, addr):
        if addr == self.game and 0 < len(data) <= 2048:
            self.send(self.tag + data)


async def bind(seat, send, *, offset=0):
    loop = asyncio.get_running_loop()
    table = []
    for index, (game, relay) in enumerate(routes(seat)):
        route = Route(index, game + offset, send)
        await loop.create_datagram_endpoint(lambda: route, local_addr=('127.0.0.1', relay + offset))
        table.append(route)

    def receive(packet):
        if valid(packet):
            route = table[packet[0]]
            route.transport.sendto(packet[1:], route.game)

    return receive


def forward(sock, send):
    sock.setblocking(False)

    def incoming():
        try:
            packet = sock.recv(2050)
            if valid(packet):
                send(packet)
        except BlockingIOError:
            pass

    def outgoing(packet):
        if valid(packet):
            try:
                sock.send(packet)
            except (BlockingIOError, ConnectionRefusedError):
                pass

    asyncio.get_running_loop().add_reader(sock.fileno(), incoming)
    return outgoing


async def switchboard(pipe):
    # One private loopback bank per role. Only the local control socket can
    # select a bank. Peer packets still pass through valid() in both directions.
    loop = asyncio.get_running_loop()
    pipe.setblocking(False)
    active = None

    def emit(seat, packet):
        if active == seat:
            try:
                pipe.send(packet)
            except (BlockingIOError, ConnectionRefusedError):
                pass

    routes = [await bind(i, lambda p, i=i: emit(i, p), offset=1000*(i+1)) for i in range(2)]
    while True:
        packet = await loop.sock_recv(pipe, 2050)
        if packet in (b"0", b"1", b"-"):
            active = None if packet == b"-" else int(packet)
        elif active is not None:
            routes[active](packet)


async def sandbox():
    # The private game namespace has only loopback plus one inherited socket.
    with socket.socket(fileno=0) as pipe:
        if sys.argv[1] == "session":
            worker = asyncio.create_task(switchboard(pipe))
        else:
            receive = await bind(int(sys.argv[1]), lambda packet: outgoing(packet))
            outgoing = forward(pipe, receive)
        child = await asyncio.create_subprocess_exec(*sys.argv[2:], stdin=asyncio.subprocess.DEVNULL)
        if sys.argv[1] == "session":
            done, _ = await asyncio.wait((worker, asyncio.create_task(child.wait())), return_when=asyncio.FIRST_COMPLETED)
            if worker in done:
                child.terminate()
                await child.wait()
                worker.result()
            worker.cancel()
            await asyncio.gather(worker, return_exceptions=True)
        return await child.wait()


if __name__ == '__main__':
    sys.exit(asyncio.run(sandbox()))
