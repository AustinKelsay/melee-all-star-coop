"""Prepare one disposable profile and the scripted route to private Arena."""
from pathlib import Path
import sys


def prepare(folder, seat, practice, *, game_select=False):
    user = folder / 'user'
    user.mkdir(parents=True, exist_ok=True)
    (folder / 'settings.ini').write_text('startup 0\nvolume 35\nslippi_spectator 0\n')
    for mode in ('direct', 'teams'):
        (user / f'{mode}-codes.json').write_text('[{"connectCode":"PEER#001","lastPlayed":""}]')
    script = '400 sy=80\n408\n480 A\n490\n@scene 8\n'
    script += '0\n' if game_select else '60 sx=61 sy=127\n77\n100 A\n110\n'
    script += '@match\n0\n'
    if practice:
        hold = 5 + 3 * seat
        script += f'@loop 24\n0 cy=-127\n{hold}\n12 cy=127\n{12+hold}\n'
    (folder / 'input.txt').write_text(script, newline='\n')


if __name__ == '__main__':
    prepare(Path(sys.argv[1]), int(sys.argv[2]), sys.argv[3] == '1', game_select=sys.argv[4:] == ['--game-select'])
