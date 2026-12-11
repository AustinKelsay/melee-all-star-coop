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
        return max(abs(n) for n in await asyncio.gather(*(p.wait() for p in players)))
    finally:
        for player in players:
            if player.returncode is None:
                player.terminate()
                await player.wait()


if __name__ == '__main__':
    sys.exit(asyncio.run(check()))
