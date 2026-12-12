"""Small, comparable receipts for completed games without sharing private logs."""
import re
import struct

from arena_friend import signature
from arena_replay import frames


def summaries(folder):
    log = (folder/'port.log').read_text(errors='replace')
    campaign = folder/'campaign.log'
    output = (campaign if campaign.is_file() else folder/'output').read_text(errors='replace')
    confirmed = set(re.findall(r'coop: confirmed game (\d+) with peer', output))
    rooms = {int(n) for n in re.findall(r'sanctuary: confirmed scene (\d+) with peer', output)}
    results = []
    for number, line in enumerate(re.findall(r'netplay summary: .*', log), 1):
        match = re.search(r'mode direct .*?ping p50 (\d+) .*?rollbacks (\d+) .*?stalls (\d+) .*?desyncs 0 result completed', line)
        if not match or str(number) not in confirmed:
            continue
        path = folder/f'Encounter-{number:03}.slp'
        try:
            code = signature(frames(path.read_bytes()))
        except (ValueError, OSError, struct.error):
            continue
        ping, corrections, stalls = match.groups()
        fight = number - sum(room < number for room in rooms)
        results.append(f'Fight {fight}  {code}  {ping} ms  {corrections} rollbacks  {stalls} stalls')
    return results
