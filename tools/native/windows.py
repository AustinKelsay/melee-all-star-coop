"""Windows campaign seats for private invitations and shared-screen play."""
import asyncio
from contextlib import suppress
import os
from pathlib import Path
import sqlite3
import sys
import tempfile

import records
from .invite import local_settings, object_library
from .seat import prepare
from . import pro_ai

ROOT = Path(__file__).resolve().parents[2]
GAME = ROOT/'.local/arena/MeleeUnlocked-1.0.70'


def _settings(classic, walk, team, from_launcher, bosses, heavy_ok):
    env = dict(COOP_WINDOW='1', COOP_PROBE='duo', YOUGAME_AGENT_COPY='1',
               MELEE_ARENA_NO_VIEWER='1', MELEE_PRO_AI_NO_DOWNLOAD='1',
               MELEE_ARENA_TEST_PLAN='cpu:0:0-2-5,cpu:0:1-20-5,doubles:0')
    if bosses:
        if not pro_ai.boss_ready(cached=True):
            raise ValueError("RL Boss pack changed. Verify Setup and retry.")
        env.update(MELEE_PRO_AI_BOSS='1', MELEE_PRO_AI_BOSS_DIR=str(pro_ai.BOSSES/'ProAI'))
        env['MELEE_PRO_AI_HEAVY'] = str(int(heavy_ok))
        if bosses == 2:
            if not pro_ai.boss_plus_ready(cached=True):
                raise ValueError("RL Bosses+ changed. Verify Setup and retry.")
            env['MELEE_PRO_AI_BOSS_PLUS_DIR'] = str(pro_ai.BOSSES_PLUS/'ProAI')
    if from_launcher:
        env['COOP_FROM_LAUNCHER'] = '1'
    if team:
        env.update(COOP_TEAM_SELECT='1', COOP_GAME_SELECT='1')
    if classic:
        env['COOP_CLASSIC'] = classic
        if walk:
            env['COOP_WALK'] = '1'
            library = object_library(ROOT, "win32")
            if library:
                env["MELEE_GAME_DLL"] = str(library)
    return env


def _args(folder, disc, seat, display):
    if '--headless' not in display:
        display = ['--true-widescreen=fit', '--sharpness', '0.28', *display]
    args = [GAME/'melee_source.exe', '--iso', disc, *display,
            '--script', folder/'input.txt', '--replay-dir', folder, '--log-file', folder/'port.log',
            '--user-dir', folder/'user', '--card-dir', folder/'cards', '--settings-path', folder/'settings.ini',
            '--load-settings', '--time-base', '1', '--arena-test', f'{seat}/2/44000']
    return list(map(str, args))


def command(folder, disc, seat, practice, classic=None, *, walk=False, team=False, from_launcher=False, bosses=False, heavy_ok=False, volume=35):
    prepare(folder, seat, practice, game_select=team)
    env = _settings(classic, walk, team, from_launcher, bosses, heavy_ok)
    env.update(COOP_NATIVE='1', COOP_PAIR='1')
    if pro_ai.expanded(classic):
        env.update(COOP_PRO_AI='2', MELEE_PRO_AI_DIR=str(pro_ai.PLUS/'ProAI'))
    elif pro_ai.selected(classic):
        env['COOP_PRO_AI'] = '1'
    if seat:
        env['COOP_GUEST'] = '1'
    if practice:
        env['COOP_PRACTICE'] = '1'
    return _args(folder, disc, seat, ['--window', '896x504', '--scale', '1', '--volume', str(volume)]), env


def local_commands(folder, disc, classic, *, solo=False, walk=False, team=False, fullscreen=False,
                   practice_fight=0, partner=20, partner_level='pro', partner_mode=None, rule_preset='', rule_mask=None,
                   from_launcher=False, bosses=False, heavy_ok=False, pro_pack=0, volume=35):
    """One visible controller owner and a silent P2 on Arena's loopback transport."""
    if classic and classic.endswith(('-1v1', '-outnumbered')):
        if not solo:
            raise ValueError("True Solo requires a Solo Run")
        partner_mode = 'none'
    if solo and partner_mode == 'none':
        classic = local_settings(classic, 'none', '1v1')
        team = False
    seats = folder/'seats'
    seats.write_bytes(bytes(4096))
    prepare(folder/'0', 0, False, game_select=team, local=True)
    prepare(folder/'1', 1, False, local=True)
    env = _settings(classic, walk, team, from_launcher, bosses, heavy_ok)
    env['COOP_SEATS_FILE'] = str(seats)
    if pro_pack:
        env.update(COOP_PRO_AI=str(pro_pack),
                   MELEE_PRO_AI_DIR=str((pro_ai.PLUS if pro_pack == 2 else GAME)/'ProAI'))
    if solo:
        env['COOP_SOLO'] = '1'
        if partner_mode != 'none':
            pro = partner_mode == 'pro' if partner_mode else partner_level == 'pro'
            level = 7 if pro or partner_level == 'pro' else partner_level
            env['COOP_RETURN_CPU'] = f'{partner}/{level}'
            if pro and pro_pack:
                env['COOP_PRO_PARTNER'] = '1'
    if practice_fight:
        env['COOP_FIGHT'] = str(practice_fight)
    if rule_preset:
        env['COOP_RULE_PRESET'] = rule_preset
    if rule_mask is not None:
        env['COOP_RULE_MASK'] = str(rule_mask)
    guest = dict(env, COOP_GUEST='1', MELEE_NO_GC_ADAPTER='1', SDL_AUDIODRIVER='dummy')
    display = ['--fullscreen'] if fullscreen else ['--window', '1152x648']
    if fullscreen:
        env['COOP_FULLSCREEN'] = '1'
    return [(_args(folder/'0', disc, 0, [*display, '--scale', '1', '--volume', str(volume)]), env),
            (_args(folder/'1', disc, 1, ['--headless', '--hidden', '--volume', '0']), guest)]


def _folder(records_root):
    arena = (records_root or ROOT/'.local')/'arena'
    arena.mkdir(parents=True, exist_ok=True)
    folder = Path(tempfile.mkdtemp(dir=arena, prefix='play.'))
    print('Local co-op logs:', folder, flush=True)
    return folder


async def _spawn(folder, args, settings):
    env = {k: v for k, v in os.environ.items() if not k.startswith(('COOP_', 'MELEE_', 'YOUGAME_'))}
    # Merging handles can split stderr confirmation lines in the middle of a number.
    with (folder/'output').open('wb') as log, (folder/'campaign.log').open('wb') as campaign:
        return await asyncio.create_subprocess_exec(
            *args, cwd=folder, env={**env, **settings}, stdin=asyncio.subprocess.DEVNULL,
            stdout=log, stderr=campaign)


async def _career(folder, classic, mode, env):
    if os.environ.get('COOP_VIRTUAL') == '1' or not classic:
        return
    root = folder.parent.parent  # <records root>/arena/play.*
    try:
        lobby = await asyncio.to_thread(records.main_view, root, (folder, classic, mode), lobby=True)
        medals, fighters, summary = lobby.split('|', 2)
        env.update(COOP_TROPHIES=medals, COOP_FIGHTER_CLEARS=fighters, COOP_BEST=summary,
                   COOP_SKY=str(root/'records/sky'))
    except (OSError, sqlite3.Error, ValueError) as exc:
        print(f'Career records unavailable. {exc}', file=sys.stderr)


async def _refresh_host():
    # A portable update preserves the extracted game and its Pro AI files.
    # Reuse first-run installation to refresh only the cached executable.
    if (ROOT/'native.version').is_file():
        from .guest import setup
        await asyncio.to_thread(setup)


async def launch(disc, seat, practice, classic=None, *, walk=False, team=False, from_launcher=False,
                 bosses=False, heavy_ok=False, volume=35, records_root=None):
    await _refresh_host()
    folder = _folder(records_root)
    args, settings = command(folder, disc, seat, practice, classic, walk=walk, team=team,
                             from_launcher=from_launcher, bosses=bosses, heavy_ok=heavy_ok, volume=volume)
    if not practice:
        await _career(folder, classic, 'guest' if seat else 'native', settings)
    return await _spawn(folder, args, settings), folder


async def launch_local(disc, classic, *, solo=False, walk=False, team=False, fullscreen=False,
                       practice_fight=0, partner=20, partner_level='pro', partner_mode=None, rule_preset='', rule_mask=None,
                       from_launcher=False, bosses=False, heavy_ok=False, pro_pack=0, volume=35, records_root=None):
    await _refresh_host()
    folder = _folder(records_root)
    commands = local_commands(folder, disc, classic, solo=solo, walk=walk, team=team, fullscreen=fullscreen,
                              practice_fight=practice_fight, partner=partner, partner_level=partner_level, partner_mode=partner_mode,
                              rule_preset=rule_preset, rule_mask=rule_mask, from_launcher=from_launcher, bosses=bosses, heavy_ok=heavy_ok,
                              pro_pack=pro_pack, volume=volume)
    if not practice_fight:
        await _career(folder, classic, 'solo' if solo else 'local', commands[0][1])
    children = []
    waits = []
    try:
        for seat, (args, settings) in enumerate(commands):
            # Keep ownership if cancellation arrives between CreateProcess and its result.
            spawning = asyncio.create_task(_spawn(folder/str(seat), args, settings))
            try:
                child = await asyncio.shield(spawning)
            except asyncio.CancelledError:
                result, = await asyncio.gather(spawning, return_exceptions=True)
                if not isinstance(result, BaseException):
                    children.append(result)
                raise
            children.append(child)
        waits = [asyncio.create_task(p.wait()) for p in children]
        done, _ = await asyncio.wait(waits, return_when=asyncio.FIRST_COMPLETED)
        return next(w.result() for w in waits if w in done)
    finally:
        for child in children:
            if child.returncode is None:
                with suppress(ProcessLookupError):
                    child.terminate()
        # Windows terminate() calls TerminateProcess. Reap before releasing the lobby.
        await asyncio.gather(*(waits or [p.wait() for p in children]))
