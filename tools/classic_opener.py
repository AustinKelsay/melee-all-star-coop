"""Verify a private headless Classic opening fight from both Slippi game starts."""
from pathlib import Path
import re
import sys

from arena_replay import compare, frames, session_log


def game_start(data):
    marker = b"raw[$U#l"
    start = data.index(marker) + len(marker) + 4
    # Skip the event size table. The game start includes the four slot blocks.
    pos = start + 1 + data[start+1]
    if pos + 0x65 + 4*0x24 > len(data) or data[pos] != 0x36:
        raise ValueError("No game start after event table")
    return pos


def setup(data):
    pos = game_start(data)
    stage = int.from_bytes(data[pos+0x13:pos+0x15], 'big')
    cpus = [pos + 0x65 + port*0x24 for port in (2, 3)]
    return (stage, *(data[p] for p in cpus), *(data[p+15] for p in cpus))


def verify(root, spec):
    results = []
    length, _, seed, *options = spec.split('-')
    # All supported lengths begin Progressive with the original CPU controller.
    ai = options[1] if len(options) >= 2 else 'competitive'
    items = options[2] if len(options) >= 3 else 'off'
    expected_ai = 'on' if ai == 'competitive' else 'off'
    expected_items = {
        'off': (255, 'fffffff80000000f'),
        'classic': (2, 'ffffffffffffffff'),
        'curated': (1, 'fffffff88012608f'),
    }[items]
    for player in ('0', '1'):
        folder = root/player
        log = session_log(folder)
        match = re.search(fr'classic: seed {seed} game 1 fight 1/{length} stage (\d+) pair (\d+) (\d+) level (\d+)', log)
        if not match or 'coop: game 1 port 1' not in log or 'desyncs 0 result completed' not in log:
            raise ValueError(f'Incomplete opener for {spec} on seat {player}')
        stage, a, b, level = map(int, match.groups())
        data = (folder/'Encounter-001.slp').read_bytes()
        if setup(data) != (stage, a, b, level, level):
            raise ValueError(f'Unexpected CPU setup on seat {player}')
        # Slippi Game Start contains the item frequency and the 64-bit item
        # switch. The CPU controller comes from a separate game-to-host query.
        info = game_start(data) + 5
        actual_items = data[info+11], data[info+0x20:info+0x28].hex()
        if actual_items != expected_items:
            raise ValueError(f'Unexpected {items} Item Switch on seat {player}: {actual_items}')
        query = re.search(r'Pro AI seat asked: .*?20XX CPUs (on|off),', log)
        if not query or query[1] != expected_ai:
            raise ValueError(f'Unexpected {ai} CPU controller on seat {player}')
        results.append(frames(data))
    compare(*results, (0, 0, 300, 300))
    print(f'PASS {spec} stage {stage} pair {a} {b} level {level}')


if __name__ == '__main__':
    verify(Path(sys.argv[1]), sys.argv[2])
