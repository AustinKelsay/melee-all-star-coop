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


async def bind(seat, send):
    loop = asyncio.get_running_loop()
    table = []
    for index, (game, relay) in enumerate(routes(seat)):
        route = Route(index, game, send)
        await loop.create_datagram_endpoint(lambda: route, local_addr=('127.0.0.1', relay))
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


async def sandbox():
    # The private game namespace has only loopback plus one inherited socket.
    with socket.socket(fileno=0) as pipe:
        receive = await bind(int(sys.argv[1]), lambda packet: outgoing(packet))
        outgoing = forward(pipe, receive)
        child = await asyncio.create_subprocess_exec(*sys.argv[2:], stdin=asyncio.subprocess.DEVNULL)
        return await child.wait()


if __name__ == '__main__':
    sys.exit(asyncio.run(sandbox()))
