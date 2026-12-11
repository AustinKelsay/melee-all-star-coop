"""Run one private campaign seat. WebRTC carries ENet datagrams only."""
import argparse
import asyncio
import os
from pathlib import Path
import socket
import sys

from aiortc import RTCConfiguration, RTCIceServer, RTCPeerConnection, RTCSessionDescription

from arena_friend import DISC, verify
from . import relay
from .report import summaries
from .invite import invite, parse, version

ROOT = Path(__file__).resolve().parents[2]


async def play(args):
    seat = int(args.role == 'join')
    disc = args.disc.resolve()
    build = version()
    if (ROOT/'.local/host/native.version').read_text().strip() != build:
        raise ValueError("Rebuild the private game before connecting")
    print("Checking disc and campaign", build, flush=True)
    verify(disc, DISC, "Disc")
    lan, practice = args.lan, args.practice
    if seat:
        print("Paste your friend's HOST code and press Enter.", flush=True)
        offer, lan, practice = parse(input().strip(), build, False)
        if args.lan and not lan:
            raise ValueError("Ask the host to use LAN=1")
    if not lan:
        print("Using Google STUN for address discovery. No relay.", flush=True)
    print("Practice fights" if practice else "Live controls", flush=True)
    pc = RTCPeerConnection(RTCConfiguration(
        iceServers=[] if lan else [RTCIceServer("stun:stun.l.google.com:19302")]))
    # ENet already does its own retries on reliable messages.
    channel = pc.createDataChannel("arena", negotiated=True, id=0, ordered=False, maxRetransmits=0)
    ready, closed = asyncio.Event(), asyncio.Event()
    channel.on("open", ready.set)
    channel.on("close", closed.set)

    @pc.on("connectionstatechange")
    def state():
        if pc.connectionState in ("closed", "failed"):
            closed.set()

    def send(packet):
        if channel.readyState == "open" and channel.bufferedAmount < 65536:
            channel.send(packet)

    child = pipe = folder = None
    done = asyncio.create_task(closed.wait())
    try:
        if seat:
            await pc.setRemoteDescription(RTCSessionDescription(offer, "offer"))
        await pc.setLocalDescription(await (pc.createAnswer() if seat else pc.createOffer()))
        print("Share this once, privately. It contains connection addresses.", flush=True)
        print(invite(pc.localDescription.sdp, build, lan, practice, bool(seat)), flush=True)
        if not seat:
            print("Paste your friend's JOIN reply and press Enter.", flush=True)
            answer, network, mode = parse(input().strip(), build, True)
            if (network, mode) != (lan, practice):
                raise ValueError("The reply is for another mode")
            await pc.setRemoteDescription(RTCSessionDescription(answer, "answer"))
        connected = asyncio.create_task(ready.wait())
        await asyncio.wait([connected, done], timeout=90, return_when=asyncio.FIRST_COMPLETED)
        connected.cancel()
        if not ready.is_set() or closed.is_set():
            raise ValueError("No direct connection. Try a fresh invite on a shared private network.")
        print("Native peers connected. Close either game to leave.", flush=True)
        if sys.platform == 'win32':
            from .windows import launch
            channel.on('message', await relay.bind(seat, send))
            child, folder = await launch(disc, seat, practice)
        else:
            pipe, endpoint = socket.socketpair(type=socket.SOCK_DGRAM)
            channel.on('message', relay.forward(pipe, send))
            with endpoint:
                child = await asyncio.create_subprocess_exec(
                    ROOT/'tools/arena/play.sh', disc, '--pair-practice' if practice else '--pair',
                    stdin=endpoint, stdout=asyncio.subprocess.PIPE,
                    env=dict(os.environ, COOP_NATIVE_SEAT=str(seat)))
            line = (await child.stdout.readline()).decode().strip()
            if not line.startswith("Local co-op logs: "):
                raise ValueError("The game launcher could not start")
            print(line, flush=True)
            folder = Path(line.split(": ", 1)[1]) / str(seat)
        exited = asyncio.create_task(child.wait())
        await asyncio.wait([exited, done], return_when=asyncio.FIRST_COMPLETED)
        if exited.done() and exited.result():
            raise ValueError(f"Game stopped with exit code {exited.result()}")
        if done.done():
            print("Partner disconnected.", flush=True)
    finally:
        done.cancel()
        if child and child.returncode is None:
            child.terminate()
            await child.wait()
        if pipe:
            asyncio.get_running_loop().remove_reader(pipe.fileno())
            pipe.close()
        await pc.close()
        if folder and (folder/'port.log').is_file() and (folder/'output').is_file():
            results = summaries(folder)
            if results:
                print('Compare the short code for each fight with your partner.')
                for result in results:
                    print(result, flush=True)
            else:
                print('No confirmed replay to compare.', flush=True)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("role", choices=["host", "join"])
    parser.add_argument("--practice", action="store_true")
    parser.add_argument("--lan", action="store_true")
    parser.add_argument("--disc", type=Path, default=os.getenv("MELEE_DISC", ".local/disc.iso"))
    try:
        asyncio.run(play(parser.parse_args()))
    except (OSError, ValueError, EOFError, KeyboardInterrupt) as error:
        sys.exit(str(error) or "Session closed.")
