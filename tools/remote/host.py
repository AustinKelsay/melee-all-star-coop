"""One guest, one game, no account or signaling service."""
import argparse
import asyncio
import base64
from fractions import Fraction
import mmap
import os
from pathlib import Path
import signal
import struct
import sys
import tempfile
import time
import zlib

import av
import numpy as np
from aiortc import (RTCBundlePolicy, RTCConfiguration, RTCIceServer, RTCPeerConnection,
                    RTCRtpSender, RTCSessionDescription, AudioStreamTrack, VideoStreamTrack)

from .bridge import AUDIO, RING, VIDEO, SIZE, Pad

ROOT = Path(__file__).resolve().parents[2]
STUN = "stun:stun.l.google.com:19302"


class Picture(VideoStreamTrack):
    def __init__(self, page):
        super().__init__()
        self.page = page
        self.last = 0
        self.start = time.monotonic()

    async def recv(self):
        while True:
            seq, w, h = struct.unpack_from("<QII", self.page, 24)
            if seq > self.last and not seq % 2 and 2 <= w <= 3840 and 2 <= h <= 2160:
                pixels = self.page[VIDEO:VIDEO + w*h*4]
                if seq == struct.unpack_from("<Q", self.page, 24)[0]:
                    break
            await asyncio.sleep(.003)
        self.last = seq
        # GL rows are bottom first. Send only the latest completed game image.
        image = np.frombuffer(pixels, dtype=np.uint8).reshape(h, w, 4)[::-1]
        frame = av.VideoFrame.from_ndarray(image, format="bgra")
        frame = frame.reformat(width=960, height=540, format="yuv420p")
        frame.pts = int((time.monotonic() - self.start) * 90000)
        frame.time_base = Fraction(1, 90000)
        return frame


class Sound(AudioStreamTrack):
    def __init__(self, page):
        super().__init__()
        self.page = page
        self.pos = 0
        self.pts = 0

    async def recv(self):
        # Opus takes 20 ms of stereo PCM. Discard backlog after stalls.
        count = 960
        while True:
            end = struct.unpack_from("<Q", self.page, 16)[0]
            if end >= self.pos + count:
                break
            await asyncio.sleep(.003)
        if end - self.pos > 3 * count:
            self.pos = end - count
        start = self.pos % RING
        first = min(count, RING - start)
        data = self.page[AUDIO+start*4:AUDIO+(start+first)*4] + self.page[AUDIO:AUDIO+(count-first)*4]
        frame = av.AudioFrame(format="s16", layout="stereo", samples=count)
        frame.planes[0].update(data)
        frame.sample_rate = 48000
        frame.time_base = Fraction(1, 48000)
        frame.pts = self.pts
        self.pos += count
        self.pts += count
        return frame


def encode(prefix, sdp):
    return prefix + base64.urlsafe_b64encode(zlib.compress(sdp.encode(), 9)).decode()


def answer(code):
    if not code.startswith("P2.") or len(code) > 8192:
        raise ValueError("Expected a P2 reply")
    decoder = zlib.decompressobj()
    data = decoder.decompress(base64.b64decode(code[3:], altchars=b"-_", validate=True), 32768)
    if not decoder.eof or decoder.unused_data or not data.startswith(b"v=0\r\n"):
        raise ValueError("Incomplete reply")
    return RTCSessionDescription(data.decode(), "answer")


def configuration(lan):
    return RTCConfiguration(iceServers=[] if lan else [RTCIceServer(STUN)],
                            bundlePolicy=RTCBundlePolicy.MAX_BUNDLE)


class Session:
    def __init__(self, page, lan):
        self.lan = lan
        self.pc = pc = RTCPeerConnection(configuration(lan))
        self.pad = Pad(page)
        self.ready = asyncio.Event()
        self.done = asyncio.Event()
        for track in (Picture(page), Sound(page)):
            transceiver = pc.addTransceiver(track, direction="sendonly")
            codecs = RTCRtpSender.getCapabilities(track.kind).codecs
            transceiver.setCodecPreferences([c for c in codecs if c.mimeType in
                                              ("video/H264", "video/VP8", "audio/opus")])
        channel = pc.createDataChannel("p2", ordered=False, maxRetransmits=0)
        channel.on("open", self.ready.set)
        channel.on("message", self.pad.receive)
        channel.on("close", self.done.set)

        @pc.on("connectionstatechange")
        def state():
            if pc.connectionState in ("closed", "failed"):
                self.done.set()

    async def invite(self):
        await self.pc.setLocalDescription(await self.pc.createOffer())
        # Keep one fingerprint per media section to fit a chat message.
        sdp = "".join(line for line in self.pc.localDescription.sdp.splitlines(True)
                      if not line.startswith(("a=fingerprint:sha-384 ", "a=fingerprint:sha-512 ")))
        return encode("LAN." if self.lan else "LH1.", sdp)

    async def close(self):
        await self.pc.close()
        self.pad.release()


async def pair(session):
    print("Send this one-time invitation privately to P2. It includes connection addresses.", flush=True)
    print(await session.invite(), flush=True)
    # A terminal delivers whole lines. Avoid leaving the user's shell in
    # nonblocking mode and stop waiting promptly on Ctrl+C.
    reader = asyncio.StreamReader()
    transport, _ = await asyncio.get_running_loop().connect_read_pipe(
        lambda: asyncio.StreamReaderProtocol(reader), os.fdopen(os.dup(sys.stdin.fileno()), "rb"))
    try:
        while True:
            print("Paste the P2 reply here and press Enter.", flush=True)
            line = await reader.readline()
            if not line:
                raise SystemExit("Input closed")
            try:
                reply = answer(line.decode().strip())
                break
            except (ValueError, zlib.error):
                print("Copy the complete reply starting with P2.")
    finally:
        transport.close()
        os.set_blocking(sys.stdin.fileno(), True)
    await session.pc.setRemoteDescription(reply)
    ready = asyncio.create_task(session.ready.wait())
    done = asyncio.create_task(session.done.wait())
    await asyncio.wait((ready, done), timeout=45, return_when=asyncio.FIRST_COMPLETED)
    ready.cancel()
    done.cancel()
    if not session.ready.is_set() or session.done.is_set():
        raise SystemExit("No direct route. Retry with a fresh invitation or use a shared private network.")


async def host(args, page, path):
    session = Session(page, args.lan)
    game = None
    try:
        await pair(session)
        print("P2 connected. Starting the campaign. Close the game to end the session.", flush=True)
        cmd = [str(ROOT / "tools/arena/play.sh"), os.environ.get("MELEE_DISC", str(ROOT / ".local/disc.iso"))]
        if args.practice:
            cmd.append("--practice")
        game = await asyncio.create_subprocess_exec(*cmd, cwd=ROOT, start_new_session=True,
                                                    env=dict(os.environ, COOP_STREAM_FILE=path))
        exited = asyncio.create_task(game.wait())
        lost = asyncio.create_task(session.done.wait())
        await asyncio.wait((exited, lost), return_when=asyncio.FIRST_COMPLETED)
        if exited.done():
            if exited.result():
                raise SystemExit("Game exited unexpectedly. Check the local game logs.")
        else:
            raise SystemExit("P2 disconnected. Start a new session to play again.")
    finally:
        if game and game.returncode is None:
            try:
                os.killpg(game.pid, signal.SIGTERM)
            except ProcessLookupError:
                pass
            await game.wait()
        await session.close()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--practice", action="store_true")
    parser.add_argument("--lan", action="store_true", help="Skip public STUN for LAN or private VPN play")
    args = parser.parse_args()
    if not (ROOT / ".local/host/port/linux/full/melee_source").is_file():
        raise SystemExit("Build the campaign host first with tools/arena/build.sh")
    if not Path(os.getenv("MELEE_DISC", ROOT / ".local/disc.iso")).is_file():
        raise SystemExit("Set MELEE_DISC to your NTSC 1.02 image.")
    if not args.lan:
        print("Internet mode uses Google STUN for address discovery. No relay.", flush=True)
    with tempfile.NamedTemporaryFile(dir="/dev/shm") as file:
        file.truncate(SIZE)
        with mmap.mmap(file.fileno(), SIZE) as page:
            try:
                asyncio.run(host(args, page, file.name))
            except KeyboardInterrupt:
                pass


if __name__ == "__main__":
    main()
