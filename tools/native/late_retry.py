"""Recreate P1's missing P2 attack on the first retry of the practice Run."""
import argparse
import asyncio
import os
import sys
from pathlib import Path
from unittest.mock import patch

from . import relay

PAD_329 = bytes([0x80]) + (329).to_bytes(4, "big") + bytes([1])


def delay_retry(receive, second_replay):
    # A rematch can reuse a game route. The Slippi input header is 0x80, the
    # big-endian frame number and the sending port. Let frame 329 through
    # (replay frame 206), then hold all traffic on that route, including
    # early inputs, long enough for the host to predict through the KO.
    loop = asyncio.get_running_loop()
    held = []
    triggered = False
    waiting = False

    def release():
        nonlocal waiting
        waiting = False
        for packet in held:
            receive(packet)
        held.clear()

    def incoming(packet):
        nonlocal triggered, waiting
        if relay.valid(packet) and packet[0] != 0:
            if waiting:
                held.append(packet)
                return
            if not triggered and PAD_329 in packet and second_replay.is_file():
                triggered = waiting = True
                loop.call_later(.8, release)
                print('Holding retry traffic after P2 frame 329', flush=True)
        receive(packet)

    return incoming


if __name__ == '__main__':
    if os.environ.get('COOP_VIRTUAL') != '1':
        raise SystemExit('Use the isolated native practice test')
    from .play import play
    second_replay = Path(sys.argv[1])
    args = argparse.Namespace(role='host', lan=True, practice=True,
                              disc=Path(os.getenv('MELEE_DISC', '.local/disc.iso')))
    forward = relay.forward
    with patch.object(relay, 'forward', lambda pipe, send: delay_retry(forward(pipe, send), second_replay)):
        asyncio.run(play(args))
