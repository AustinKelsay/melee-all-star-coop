"""Entry point for the portable Windows guest."""
import argparse
import asyncio
import hashlib
from pathlib import Path
import shutil
import sys

from .build_windows import release
from .windows import GAME, ROOT


def install(game, exe, extract):
    target = game/'melee_source.exe'
    marker = game/'campaign.sha256'
    checksum = hashlib.sha256(exe.read_bytes()).hexdigest()
    if not (marker.is_file() and (game/'melee_game.dll').is_file() and (game/'Sys').is_dir()):
        marker.unlink(missing_ok=True)
        game.parent.mkdir(parents=True, exist_ok=True)
        extract()
    if not target.is_file() or hashlib.sha256(target.read_bytes()).hexdigest() != checksum:
        shutil.copyfile(exe, target.with_suffix('.new'))
        target.with_suffix('.new').replace(target)
    marker.write_text(checksum)


def setup():
    def unpack():
        print('Preparing game files. The first run downloads about 175 MB from GitHub.', flush=True)
        release()
    install(GAME, ROOT/'host.exe', unpack)


def main():
    from .play import play
    parser = argparse.ArgumentParser()
    parser.add_argument('disc', nargs='?', type=Path)
    args = parser.parse_args()
    if not args.disc or args.disc == Path('.'):
        print('Drag your clean Melee ISO into this window and press Enter.', flush=True)
        args.disc = Path(input().strip().strip('"'))
    if not args.disc.is_file():
        raise ValueError('Disc not found. Drag the ISO onto Join.cmd.')
    setup()
    args.role, args.lan, args.practice = 'join', False, False
    asyncio.run(play(args))


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, EOFError, KeyboardInterrupt) as error:
        sys.exit(str(error) or 'Session closed.')
