"""Exchange real one-time codes between two independent launcher processes."""
import asyncio
from pathlib import Path
import subprocess
import sys
import tempfile


async def check():
    players = []

    async def until(player, prefix):
        while line := await asyncio.wait_for(player.stdout.readline(), 60):
            if line.startswith(prefix):
                return line
        raise RuntimeError(f"Launcher exited before {prefix!r}")

    async def start(role):
        player = await asyncio.create_subprocess_exec(
            sys.executable, '-m', 'native.play', role, '--lan', *(['--practice'] if sys.argv[1] == 'native' else []),
            stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        players.append(player)
        return player

    try:
        host, guest = await start('host'), await start('join')
        guest.stdin.write(await until(host, b'HOST.'))
        host.stdin.write(await until(guest, b'JOIN.'))
        root = Path(tempfile.mkdtemp(dir='.local/arena', prefix='native.')).resolve()
        for seat, player in enumerate(players):
            line = await until(player, b'Local co-op logs: ')
            path = Path(line.decode().strip().split(': ', 1)[1])
            (root / str(seat)).symlink_to(path / str(seat))
        print('Local co-op logs:', root, flush=True)
        status = await asyncio.gather(*(p.wait() for p in players))
        if any(status):
            raise RuntimeError(f"Launchers exited with {status}")
        codes = []
        for player in players:
            lines = (await player.stdout.read()).splitlines()
            codes.append([line.split()[2] for line in lines if line.startswith(b'Fight ')])
        if codes[0] != codes[1] or len(codes[0]) != (3 if sys.argv[1] == 'native' else 1):
            raise ValueError(f"Missing or inconsistent post-game signatures: {codes}")
        return 0
    finally:
        for player in players:
            if player.returncode is None:
                player.terminate()
                await player.wait()


if __name__ == '__main__':
    sys.exit(asyncio.run(check()))
