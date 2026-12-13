"""Remember only the latest local session and export allowlisted facts on demand."""
import argparse
import json
from pathlib import Path
import re
import sys

from .report import summaries
from .invite import campaign_name, classic_settings

STAGES = {
    'build': 'Campaign build', 'disc': 'Disc verification', 'runtime': 'Game setup',
    'udp': 'Local UDP', 'checked': 'Local checks passed', 'invite': 'Invitation exchange',
    'connecting': 'Direct connection', 'probe': 'Peer round trip', 'launch': 'Starting game',
    'game': 'Game running', 'closed': 'Game closed', 'left': 'Partner disconnected',
}


class Session:
    def __init__(self, root, role):
        self.root, self.role = root, role
        self.file = root/'.local'/f'last-{role}.json'
        self.state = {}

    def __enter__(self):
        self.file.parent.mkdir(parents=True, exist_ok=True)
        self.mark('build')
        return self

    def __exit__(self, kind, error, trace):
        if kind:
            self.mark(self.state['stage'], failed=True)

    def mark(self, stage, folder=None, **fields):
        if folder:
            self.state['log'] = folder.relative_to(self.root/'.local/arena').as_posix()
        self.state.update(fields, stage=stage)
        temp = self.file.with_suffix('.tmp')
        temp.write_text(json.dumps(self.state))
        temp.replace(self.file)


def details(folder):
    engine = folder/'port.log'
    campaign = folder/'campaign.log'
    if not campaign.is_file():
        campaign = folder/'output'
    if not campaign.is_file() or not engine.is_file():
        return ['Game logs unavailable']
    output = campaign.read_text(errors='replace')
    ports = re.findall(r'^play: local GC port ([0-4])$', output, re.M)
    lines = []
    if ports:
        lines.append('Controller  ' + ('GC port '+ports[-1] if ports[-1] != '0' else 'Keyboard fallback'))
    screens = re.findall(r'^play: screen ([0-7]) ballot ', output, re.M)
    if screens:
        names = ('Lobby', 'Loading', 'Fight', 'Rest', 'Victory', 'Defeat', 'Interrupted',
                 'Route decision')
        lines.append('Last screen  '+names[int(screens[-1])])
    codes = {line.split()[1]: line.split()[2] for line in summaries(folder)}
    log = engine.read_text(errors='replace')
    for n, row in enumerate(re.findall(r'^netplay summary: mode direct .*', log, re.M), 1):
        stats = re.search(r'ping p50 ([0-9]+) p95 ([0-9]+) max [0-9]+ rollbacks ([0-9]+) '
                          r'max-rollback ([0-9]+) stalls ([0-9]+).*?desyncs ([0-9]+) result (\w+)', row)
        if not stats:
            lines.append(f'Fight {n}  incomplete summary')
            continue
        ping, p95, count, depth, stalls, desyncs, result = stats.groups()
        status = 'confirmed '+codes[str(n)] if str(n) in codes else 'unconfirmed'
        if result != 'completed':
            status = 'interrupted'
        lines += [f'Fight {n}  {status}', f'  Median {ping} ms  p95 {p95} ms  rollbacks {count}  '
                  f'peak {depth} frames  stalls {stalls}  desyncs {desyncs}']
    if 'coop: result mismatch' in output:
        lines.append('Outcome disagreement')
    if 'coop: result timeout' in output:
        lines.append('Peer confirmation timed out')
    return lines


def export(root, role, target):
    session = Session(root, role)
    if not session.file.is_file():
        raise ValueError('Run a check or start a session first.')
    state = json.loads(session.file.read_text())
    stage = STAGES.get(state.get('stage'), 'Unknown step')
    lines = ['THE LAST HEART  /  Playtest report',
             ('Windows' if sys.platform == 'win32' else 'Linux') + (' guest' if role == 'join' else ' host'),
             ('Failed during ' if state.get('failed') else '') + stage]
    build = state.get('build')
    if isinstance(build, str) and re.fullmatch('[0-9a-f]{24}', build):
        lines.append('Build  '+build)
    device = state.get('adapter')
    if device in ('absent', 'visible', 'unknown'):
        lines.append('Adapter  '+device)
    if 'practice' in state:
        lines.append('Practice' if state['practice'] else 'Live controls')
    classic = state.get('classic')
    if isinstance(classic, str) and classic:
        try:
            validated = classic_settings(classic)
            lines.append(campaign_name(validated)+'  '+validated)
        except ValueError:
            pass  # Never put free-form data from the session in the report.
    rtt = state.get('rtt')
    if type(rtt) is int and 0 <= rtt <= 60000:
        lines.append(f'Peer round trip  {rtt} ms')
    log = state.get('log')
    if isinstance(log, str) and re.fullmatch(r'play\.[a-zA-Z0-9_]+(?:/[01])?', log):
        lines.extend(details(root/'.local/arena'/log))
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_text('\n'.join(lines)+'\n', encoding='utf-8')
    return target


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('role', choices=['host', 'join'])
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    destination = root.parent if sys.platform == 'win32' else root/'dist'
    try:
        path = export(root, args.role, destination/'Last-Heart-Report.txt')
    except (OSError, ValueError) as error:
        sys.exit(str(error))
    print(path.read_text(encoding='utf-8'))
    print('Saved', path.name if sys.platform == 'win32' else 'dist/'+path.name)
