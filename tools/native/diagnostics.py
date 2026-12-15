"""Remember only the latest local session and export allowlisted facts on demand."""
import argparse
import json
from pathlib import Path
import re
import sys
from tempfile import NamedTemporaryFile

from .report import scenes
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
    log = engine.read_text(errors='replace')
    for scene in scenes(folder, log, output):
        stats = re.search(r'ping p50 ([0-9]+) p95 ([0-9]+) max [0-9]+ rollbacks ([0-9]+) '
                          r'max-rollback ([0-9]+) stalls ([0-9]+).*?desyncs ([0-9]+) result (\w+)', scene.row)
        if not stats:
            lines.append(f'{scene.label}  incomplete summary')
            continue
        ping, p95, count, depth, stalls, desyncs, result = stats.groups()
        status = scene.status if result == 'completed' else 'interrupted'
        lines += [f'{scene.label}  {status}', f'  Median {ping} ms  p95 {p95} ms  rollbacks {count}  '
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
    return write_report(target, '\n'.join(lines))


def report_path(root):
    destination = root.parent if sys.platform == 'win32' else root/'dist'
    return destination/'Last-Heart-Report.txt'


def write_report(target, text):
    target.parent.mkdir(parents=True, exist_ok=True)
    out = NamedTemporaryFile('w', dir=target.parent, encoding='utf-8', delete=False)
    temp = Path(out.name)
    try:
        with out:
            out.write(text.rstrip() + '\n')
        temp.replace(target)
    finally:
        temp.unlink(missing_ok=True)
    return target


def export_latest(root):
    """The GUI launches seats directly, without the CLI's last-role marker."""
    import playtest_report as playtest

    def sessions():
        for folder in (root/'.local/arena').glob('play.*'):
            for seat in (folder/'0', folder/'1', folder):
                log = playtest.campaign_log(seat)
                if log.is_file():
                    yield log.stat().st_mtime_ns, folder, log
                    break  # Only compare seat 1 against seat 0, never count both.

    target = report_path(root)
    latest = max(sessions(), default=None)
    if latest is None:
        markers = [(s.file.stat().st_mtime_ns, s.role) for s in
                   (Session(root, 'host'), Session(root, 'join')) if s.file.is_file()]
        if not markers:
            raise ValueError('No playtest sessions yet. Start a game first.')
        return export(root, max(markers)[1], target), 'Latest connection check'
    _, folder, log = latest
    runs = playtest.session_runs(folder, log)
    text = playtest.render_text(runs)
    facts = details(log.parent)
    if facts:
        text += '\n\n' + '\n'.join(facts)
    summary = f'{len(runs)} Run{"s" if len(runs) != 1 else ""}' if runs else 'Session diagnostics'
    return write_report(target, text), summary


if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    parser.add_argument('role', choices=['host', 'join'])
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    try:
        path = export(root, args.role, report_path(root))
    except (OSError, ValueError) as error:
        sys.exit(str(error))
    print(path.read_text(encoding='utf-8'))
    print('Saved', path.name if sys.platform == 'win32' else 'dist/'+path.name)
