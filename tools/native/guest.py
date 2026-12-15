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


def setup(progress=None):
    # Extraction completes before the campaign executable is in place.
    ready = dict(stage='ready', percent=100, bytes=0, totalBytes=0)

    def report(event):
        if event['stage'] == 'ready':
            ready.update(event)
        else:
            progress(event)

    def unpack():
        if progress is None:
            print('Preparing game files. The first run downloads about 175 MB from GitHub.', flush=True)
            release()
        else:
            release(progress=report)

    install(GAME, ROOT/'host.exe', unpack)
    if progress is not None:
        progress(ready)


def main():
    from .play import play
    parser = argparse.ArgumentParser()
    parser.add_argument('disc', nargs='?', type=Path)
    parser.add_argument('--check', action='store_true')
    args = parser.parse_args()
    if not args.disc or args.disc == Path('.'):
        print('Drag your clean Melee ISO into this window and press Enter.', flush=True)
        args.disc = Path(input().strip().strip('"'))
    args.role, args.lan, args.practice = 'join', False, False
    asyncio.run(play(args, setup))


if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, EOFError, KeyboardInterrupt) as error:
        sys.exit(str(error) or 'Session closed.')
