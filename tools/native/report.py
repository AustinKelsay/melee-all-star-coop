"""Small, comparable receipts for completed games without sharing private logs."""
import re
import struct
from typing import NamedTuple

from arena_friend import signature
from arena_replay import frames


class Scene(NamedTuple):
    label: str
    row: str
    status: str
    receipt: str = ''


def scenes(folder, log, output):
    """Recordings count every scene. Only combat advances the fight receipts."""
    confirmed = set()
    rooms = {}
    previous = 0
    # If the connection closes during a visit there is no peer confirmation.
    # Its recording follows the fight that opened the room, including retries.
    for game, room in re.findall(r'coop: confirmed game ([0-9]+) with peer|'
                                 r'sanctuary: confirmed scene ([0-9]+) with peer|'
                                 r'sanctuary: visit [0-9]+ before fight [0-9]+ hearts [0-9]+', output):
        if game:
            previous = int(game)
            confirmed.add(previous)
        elif room:
            rooms[int(room)] = True
        elif previous:
            rooms.setdefault(previous+1, False)
    fight = visit = 0
    for number, line in enumerate(re.findall(r'netplay summary: .*', log), 1):
        if not line.startswith('netplay summary: mode direct '):
            continue
        match = re.search(r'ping p50 (\d+) .*?rollbacks (\d+) .*?stalls (\d+) .*?desyncs 0 result completed\b', line)
        if number in rooms:
            visit += 1
            status = 'confirmed' if match and rooms[number] else 'unconfirmed'
            yield Scene(f'Sanctuary {visit}', line, status)
            continue
        fight += 1
        label = f'Fight {fight}'
        if match and number in confirmed:
            try:
                path = folder/f'Encounter-{number:03}.slp'
                code = signature(frames(path.read_bytes()))
            except (ValueError, OSError, struct.error):
                pass
            else:
                ping, corrections, stalls = match.groups()
                receipt = f'{label}  {code}  {ping} ms  {corrections} rollbacks  {stalls} stalls'
                yield Scene(label, line, 'confirmed '+code, receipt)
                continue
        yield Scene(label, line, 'unconfirmed')


def summaries(folder):
    log = (folder/'port.log').read_text(errors='replace')
    campaign = folder/'campaign.log'
    output = (campaign if campaign.is_file() else folder/'output').read_text(errors='replace')
    return [s.receipt for s in scenes(folder, log, output) if s.receipt]
