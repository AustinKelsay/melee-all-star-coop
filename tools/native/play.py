"""Run one private campaign seat. WebRTC carries ENet datagrams only."""
import argparse
import asyncio
import os
from pathlib import Path
import socket
import sys

from aiortc import RTCConfiguration, RTCIceServer, RTCPeerConnection, RTCSessionDescription

from .diagnostics import Session
from .preflight import PeerCheck, local_checks
from . import relay
from .report import summaries
from .invite import campaign_name, classic_settings, invite, matching_reply, parse, version

ROOT = Path(__file__).resolve().parents[2]


async def play(args, setup=None):
    with Session(ROOT, args.role) as run:
        build = version()
        disc = args.disc.resolve()
        local_checks(run, disc, build, setup)
        if not getattr(args, 'check', False):
            await connect(args, run, disc, build)


def host_team_select(classic, practice):
    return bool(classic and not practice and os.getenv("SELECT") != "grid")


async def connect(args, run, disc, build):
    seat = int(args.role == 'join')
    run.mark('invite')
    lan, practice = args.lan, args.practice
    classic = classic_settings(getattr(args, 'classic', None), generate=True)
    walk = getattr(args, "walk", False)
    team = host_team_select(classic, practice)
    if walk and not classic:
        raise ValueError("The playable Sanctuary requires Classic")
    if seat:
        print("Paste your friend's HOST code and press Enter.", flush=True)
        offer, lan, practice, classic, walk, team = parse(input().strip(), build, False, with_team=True)
        if args.lan and not lan:
            raise ValueError("Ask the host to use LAN=1")
    # Fail before sending an offer or reply if either seat is missing its model.
    from . import pro_ai
    if sys.platform == "win32":
        from .windows import GAME
        pro_ai.ready(classic, GAME, windows=True)
    else:
        pro_ai.ready(classic)
    run.mark('invite', classic=classic, practice=practice)
    if not lan:
        print("Using Google STUN for address discovery. No relay.", flush=True)
    if classic:
        print(campaign_name(classic), classic,
              "/ Playable Sanctuary" if walk else "/ Rest ballot", flush=True)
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

    probe = PeerCheck(send)
    channel.on('message', probe.receive)
    child = pipe = folder = None
    done = asyncio.create_task(closed.wait())
    try:
        if seat:
            await pc.setRemoteDescription(RTCSessionDescription(offer, "offer"))
        await pc.setLocalDescription(await (pc.createAnswer() if seat else pc.createOffer()))
        print("Share this once, privately. It contains connection addresses.", flush=True)
        print(invite(pc.localDescription.sdp, build, lan, practice, bool(seat), classic, walk=walk, team=team), flush=True)
        if not seat:
            print("Paste your friend's JOIN reply and press Enter.", flush=True)
            answer = matching_reply(input().strip(), build, (lan, practice, classic, walk, team))
            await pc.setRemoteDescription(RTCSessionDescription(answer, "answer"))
        run.mark('connecting', practice=practice, classic=classic)
        connected = asyncio.create_task(ready.wait())
        await asyncio.wait([connected, done], timeout=90, return_when=asyncio.FIRST_COMPLETED)
        connected.cancel()
        if not ready.is_set() or closed.is_set():
            raise ValueError("No direct connection. Try a fresh invite on a shared private network.")
        run.mark('probe')
        rtt = await probe.measure(closed)
        print(f'Peer round trip OK ({rtt} ms). Close either game to leave.', flush=True)
        run.mark('launch', rtt=rtt)
        if sys.platform == 'win32':
            from .windows import launch
            channel.on('message', await relay.bind(seat, send))
            child, folder = await launch(disc, seat, practice, classic, walk=walk, team=team)
        else:
            pipe, endpoint = socket.socketpair(type=socket.SOCK_DGRAM)
            channel.on('message', relay.forward(pipe, send))
            with endpoint:
                child = await asyncio.create_subprocess_exec(
                    ROOT/'tools/arena/play.sh', disc, '--pair-practice' if practice else '--pair', classic or '',
                    stdin=endpoint, stdout=asyncio.subprocess.PIPE,
                    env=dict(os.environ, SELECT="doubles" if team else "grid", COOP_NATIVE_SEAT=str(seat), SANCTUARY="walk" if walk else "menu"))
            line = (await child.stdout.readline()).decode().strip()
            if not line.startswith("Local co-op logs: "):
                raise ValueError("The game launcher could not start")
            print(line, flush=True)
            folder = Path(line.split(": ", 1)[1]) / str(seat)
        run.mark('game', folder=folder)
        exited = asyncio.create_task(child.wait())
        await asyncio.wait([exited, done], return_when=asyncio.FIRST_COMPLETED)
        if exited.done() and exited.result():
            raise ValueError(f"Game stopped with exit code {exited.result()}")
        run.mark('left' if done.done() else 'closed')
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
    parser.add_argument("--classic", metavar="LENGTH-DIFFICULTY[-SEED]")
    parser.add_argument("--walk", action="store_true", help="Offer a playable Classic Sanctuary")
    parser.add_argument("--practice", action="store_true")
    parser.add_argument("--check", action="store_true")
    parser.add_argument("--lan", action="store_true")
    parser.add_argument("--disc", type=Path, default=os.getenv("MELEE_DISC", ".local/disc.iso"))
    try:
        asyncio.run(play(parser.parse_args()))
    except (OSError, ValueError, EOFError, KeyboardInterrupt) as error:
        sys.exit(str(error) or "Session closed.")
