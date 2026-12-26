"""Prepare one disposable profile and the scripted route to private Arena."""
from pathlib import Path


def prepare(folder, seat, practice, *, game_select=False, local=False, quick=False):
    user = folder / 'user'
    user.mkdir(parents=True, exist_ok=True)
    settings = 'startup 0\nvolume 35\nslippi_spectator 0\n'
    if local:
        settings += 'showping 0\n'
    (folder / 'settings.ini').write_text(settings)
    for mode in ('direct', 'teams'):
        (user / f'{mode}-codes.json').write_text('[{"connectCode":"PEER#001","lastPlayed":""}]')
    if local and quick:
        # The private engine opens the roster itself on both consoles.
        (folder / 'input.txt').write_text('0\n')
        return
    script = '400 sy=80\n408\n480 A\n490\n@scene 8\n'
    script += '0\n' if game_select else '60 sx=61 sy=127\n77\n100 A\n110\n'
    script += '@match\n0\n'
    if practice:
        hold = 5 + 3 * seat
        script += f'@loop 24\n0 cy=-127\n{hold}\n12 cy=127\n{12+hold}\n'
    (folder / 'input.txt').write_text(script, newline='\n')


if __name__ == '__main__':
    import argparse
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path)
    parser.add_argument('seat', type=int, choices=(0, 1))
    parser.add_argument('practice', type=int, choices=(0, 1))
    parser.add_argument('--game-select', action='store_true')
    parser.add_argument('--local', action='store_true')
    parser.add_argument('--quick', action='store_true')
    prepare(**vars(parser.parse_args()))
