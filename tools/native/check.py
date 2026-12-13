"""Exchange real one-time codes between two independent launcher processes."""
import asyncio
import os
from pathlib import Path, PureWindowsPath
import re
import sys
import tempfile


def wine_recording(wine, kit, reported):
    """Only compare the replays created by this extraction of the ZIP."""
    folder = PureWindowsPath(reported)
    if (not re.fullmatch(r'Windows Guest\.[A-Za-z0-9]{6}', kit) or
            folder.parent != PureWindowsPath('C:/')/kit/'App/.local/arena' or
            not re.fullmatch(r'play\.[a-z0-9_]+', folder.name)):
        raise ValueError("Unexpected guest recording directory")
    return Path(wine)/'prefix/drive_c'/kit/'App/.local/arena'/folder.name


def verify_guest_report(report, host, codes):
    """Compare the file written by Report.cmd to the Linux peer's confirmations."""
    rooms = {int(n) for n in re.findall(r'sanctuary: confirmed scene (\d+) with peer', host)}
    expected = []
    visit = 0
    for scene in range(1, len(codes)+len(rooms)+1):
        if scene in rooms:
            visit += 1
            expected.append(f'Sanctuary {visit}  confirmed')
        else:
            fight = scene-visit
            if fight > len(codes):
                raise ValueError("Missing host fight receipt before a Sanctuary visit")
            expected.append(f'Fight {fight}  confirmed '+codes[fight-1].decode('ascii'))
    actual = [line for line in report.splitlines() if line.startswith(('Fight ', 'Sanctuary '))]
    if actual != expected:
        raise ValueError("Report.cmd disagrees with the Linux fight codes or Sanctuary order")


def journey_settings(mode, pool):
    from .invite import classic_settings
    return classic_settings(f"7-easy-33811-{pool}-vanilla-curated-themed-teamwork-boss-{mode}")


def rehearsal_ai(env):
    if env.get("COOP_TEST_ADAPTIVE")=="1":
        return "adaptive"
    return "pro" if env.get("COOP_TEST_PRO")=="1" else "progressive"


def rehearsal_settings(env):
    """Choose the host's public settings before creating the private link."""
    full_run = env.get("COOP_TEST_NATIVE_RUN") == "1"
    ai = rehearsal_ai(env)
    spec = '13-hard-33811'
    if plus:=env.get("COOP_TEST_PLUS"):
        if full_run or plus not in ("112","1055","544"):
            raise ValueError("Use the short rehearsal for Plus seeds 112, 1055 or 544")
        style = "adaptive+" if ai=="adaptive" else "pro+"
        spec = f"13-hard-{plus}-curated-{style}-off"
    elif journey:=env.get("COOP_TEST_JOURNEY"):
        if ai!="progressive":
            raise ValueError("The paired trained rehearsal uses Classic")
        pool = env.get("STAGES", "curated") if full_run else "curated"
        spec = journey_settings(journey, pool)
    elif full_run:
        spec = f'7-easy-33811-curated-{ai}-off-themed-classic-boss'
    elif ai!="progressive":
        spec += f"-curated-{ai}-off"
    elif env.get("COOP_TEST_MILESTONE") == "1":
        spec = '7-easy-33811-curated-progressive-off-themed'
    elif env.get("COOP_TEST_RULES") == "1":
        spec += '-home-progressive-curated-themed-teamwork-encore'
    elif env.get('COOP_TEST_DOUBLES'):
        seed = 66990 if env.get('COOP_TEST_DOUBLES') == 'split' else 33811
        spec = f'13-hard-{seed}-curated-competitive-off-shuffle-doubles'
    elif env.get('COOP_TEST_TEAMWORK') == '1':
        spec += '-curated-competitive-off-shuffle-teamwork'
    if env.get('COOP_TEST_BOSS') == '1':
        if not env.get('COOP_TEST_DOUBLES') or len(spec.split('-'))!=8:
            raise ValueError("Use the Doubles Practice opener for Boss Duo")
        spec += '-boss'
    return spec


async def check():
    root = Path(tempfile.mkdtemp(dir='.local/arena', prefix='native.')).resolve()
    players = []
    wine = os.getenv("COOP_WINE_TEST")
    late = sys.argv[1] == "native" and os.getenv("COOP_LATE_RETRY") == "1"

    classic = os.getenv('COOP_TEST_CLASSIC') == '1'
    milestone = os.getenv('COOP_TEST_MILESTONE') == '1'
    full_run = os.getenv('COOP_TEST_NATIVE_RUN') == '1'
    if classic and late:
        raise ValueError("The late retry fixture uses the two-fight Run")

    async def until(player, prefix):
        while line := await asyncio.wait_for(player.stdout.readline(), 60):
            if line.startswith(prefix):
                return line
        raise RuntimeError(f"Launcher exited before {prefix!r}")

    async def start(role):
        command = [sys.executable, '-m', 'native.play', role, '--lan']
        if role == 'host' and classic:
            spec = rehearsal_settings(os.environ)
            command.extend(['--classic', spec])
            if os.getenv('SANCTUARY') == 'walk':
                command.append('--walk')
        if sys.argv[1] == 'native':
            command.append('--practice')
            if role == 'host' and late:
                command = [sys.executable, '-m', 'native.late_retry', str(root/'0/Encounter-002.slp')]
        if wine and role == 'join':
            command = ['tools/native/wine.sh', 'join']
        player = await asyncio.create_subprocess_exec(
            *command,
            stdin=asyncio.subprocess.PIPE, stdout=asyncio.subprocess.PIPE)
        players.append(player)
        return player

    try:
        host, guest = await start('host'), await start('join')
        guest.stdin.write(await until(host, b'HOST.'))
        host.stdin.write(await until(guest, b'JOIN.'))
        guest.stdin.close()
        for seat, player in enumerate(players):
            line = await until(player, b'Local co-op logs: ')
            path = Path(line.decode().strip().split(': ', 1)[1])
            if wine and seat:
                path = wine_recording(wine, os.environ['COOP_WINE_KIT'], path)
            else:
                path /= str(seat)
            (root / str(seat)).symlink_to(path)
        print('Local co-op logs:', root, flush=True)
        status = await asyncio.gather(*(p.wait() for p in players))
        if any(status):
            raise RuntimeError(f"Launchers exited with {status}")
        codes = []
        for player in players:
            lines = (await player.stdout.read()).splitlines()
            if late and player == host:
                if b'Holding retry traffic after P2 frame 329' not in lines:
                    raise ValueError('The late retry test did not intercept the target input')
                log = (root/'0/port.log').read_text(errors='replace')
                replaced = re.findall(r'coop: stable report, replaced (\d+) provisional endings', log)
                if len(replaced) != 3 or int(replaced[-1]) == 0:
                    raise ValueError('No rollback across the retry KO on the host')
                from arena_replay import frames
                inputs = {}
                states = frames((root/'0/Encounter-003.slp').read_bytes(), inputs)
                for frame in range(207, 212):
                    if inputs[frame, 1] != 1.0 or states[frame, 1].action != 63:
                        raise ValueError(f'Missing corrected P2 attack on frame {frame}')
                print('Retry rolled back across the KO and retained the P2 attack', file=sys.stderr)
            codes.append([line.split()[2] for line in lines if line.startswith(b'Fight ')])
        walk = classic and os.getenv("SANCTUARY") == "walk"
        expected = (2 if walk and not milestone else 3) if sys.argv[1] == "native" else 1
        if os.getenv("COOP_TEST_GOAL_RETRY")=="1":
            expected = 2
        if os.getenv("COOP_TEST_SELECT_LEAVE")=="1":
            if not any(b"Partner disconnected." in line for line in lines):
                raise ValueError("Guest never reported that the host left")
            expected = 0
        if full_run:
            log=(root/'0/output').read_text(errors='replace')
            expected=len(re.findall(r'^score: game ',log,re.M))
            if expected<7:
                raise ValueError(f"Only {expected} fights completed")
        if codes[0] != codes[1] or len(codes[0]) != expected:
            raise ValueError(f"Missing or inconsistent post-game signatures: {codes}")
        if wine and os.getenv("COOP_CHECK_COMMANDS") == "1":
            report = Path(wine)/"prefix/drive_c"/os.environ["COOP_WINE_KIT"]/"Last-Heart-Report.txt"
            verify_guest_report(report.read_text(encoding="utf-8"),
                                (root/"0/output").read_text(errors="replace"), codes[0])
            print("PASS Report.cmd matches host fights and Sanctuary visits", file=sys.stderr)
        return 0
    finally:
        for player in players:
            if player.returncode is None:
                player.terminate()
                await player.wait()


if __name__ == '__main__':
    sys.exit(asyncio.run(check()))
