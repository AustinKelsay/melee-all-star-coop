"""Launch a separate, one-seat Windows campaign host from the private kit."""
import asyncio
import os
from pathlib import Path
import tempfile

from .seat import prepare
from . import pro_ai

ROOT = Path(__file__).resolve().parents[2]
GAME = ROOT/'.local/arena/MeleeUnlocked-1.0.70'


def command(folder, disc, seat, practice, classic=None, *, walk=False, team=False, from_launcher=False):
    prepare(folder, seat, practice, game_select=team)
    env = dict(COOP_NATIVE='1', COOP_WINDOW='1', COOP_PAIR='1', COOP_PROBE='duo',
               YOUGAME_AGENT_COPY='1', MELEE_ARENA_NO_VIEWER='1', MELEE_PRO_AI_NO_DOWNLOAD='1',
               MELEE_ARENA_TEST_PLAN='cpu:0:0-2-5,cpu:0:1-20-5,doubles:0')
    if from_launcher:
        env['COOP_FROM_LAUNCHER'] = '1'
    if team:
        env.update(COOP_TEAM_SELECT="1", COOP_GAME_SELECT="1")
    if classic:
        env['COOP_CLASSIC'] = classic
        if pro_ai.selected(classic):
            if pro_ai.expanded(classic):
                env.update(COOP_PRO_AI='2',MELEE_PRO_AI_DIR=str(pro_ai.PLUS / 'ProAI'))
            else:
                env['COOP_PRO_AI'] = '1'
        if walk:
            env['COOP_WALK'] = '1'
    if seat:
        env['COOP_GUEST'] = '1'
    if practice:
        env['COOP_PRACTICE'] = '1'
    args = [GAME/'melee_source.exe', '--iso', disc, '--window', '896x504',
            '--scale', '1', '--volume', '35', '--script', folder/'input.txt',
            '--replay-dir', folder, '--log-file', folder/'port.log', '--user-dir', folder/'user',
            '--card-dir', folder/'cards', '--settings-path', folder/'settings.ini',
            '--load-settings', '--time-base', '1', '--arena-test', f'{seat}/2/44000']
    return list(map(str, args)), env


async def launch(disc, seat, practice, classic=None, *, walk=False, team=False, from_launcher=False):
    folder = Path(tempfile.mkdtemp(dir=ROOT/'.local/arena', prefix='play.'))
    args, settings = command(folder, disc, seat, practice, classic, walk=walk, team=team, from_launcher=from_launcher)
    env = {k: v for k, v in os.environ.items() if not k.startswith(('COOP_', 'MELEE_', 'YOUGAME_'))}
    print('Local co-op logs:', folder, flush=True)
    # The engine writes stdout asynchronously. Merging handles can split
    # stderr confirmation lines in the middle of a formatted number on Windows.
    with (folder/'output').open('wb') as log, (folder/'campaign.log').open('wb') as campaign:
        child = await asyncio.create_subprocess_exec(
            *args, cwd=folder, env={**env, **settings}, stdin=asyncio.subprocess.DEVNULL,
            stdout=log, stderr=campaign)
    return child, folder
