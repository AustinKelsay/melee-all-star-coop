"""Resolve local menu choices without restarting the private Arena host."""
from pathlib import Path
import os
import sqlite3
import tempfile

from .home import career_text, quick_config
from .modes import MODES, encounter_mask, to_classic_spec


def resolve(request, library):
    args = request.split()
    if args == ["library"] and library.selection:
        kind, cfg = library.selection
    elif len(args) == 5 and args[0] == "practice":
        _, fight, length, difficulty, style = args
        kind = "couch" if style == "team" else "solo"
        cfg = quick_config(kind, "allstar", int(length), difficulty, style)
        cfg["practice_fight"] = int(fight)
    elif len(args) in (5, 6):
        kind, mode, length, difficulty, style, *rules = args
        cfg = quick_config(kind, mode, int(length), difficulty, style, *rules)
    else:
        raise ValueError("Invalid local menu request")
    models = library.controller.mutual_models
    spec = to_classic_spec(cfg, mutual_models=models, play_kind=kind)
    fight = cfg["practice_fight"] if MODES[cfg["mode"]]["campaign"] == "classic" else 0
    if not 0 <= fight <= cfg["length"]:
        raise ValueError("Invalid practice fight")
    level = cfg["partner_level"]
    return " ".join(map(str, (spec, fight, kind, cfg["roster"], cfg["partner"], 7 if level == "pro" else level,
                              cfg["partner_mode"], cfg["mode"], encounter_mask(cfg, models), int(cfg["walk"]))))


def prepare(root, library, request):
    from records import main_view, register
    route = resolve(request, library)
    spec, _, kind, *_ = route.split()
    data = library.controller.records_root
    # Each selection gets a new, registered log. Linking the one file into
    # the private mount keeps the records database outside the game sandbox.
    target = root/"score"
    target.unlink(missing_ok=True)
    if os.environ.get("COOP_VIRTUAL") != "1":
        arena = data/"arena"
        arena.mkdir(exist_ok=True)
        room = Path(tempfile.mkdtemp(dir=arena, prefix="play."))
        register(data, room, spec, "solo" if kind == "solo" else "local")
        (room/"0").mkdir()
        log = room/"0"/"campaign.log"
        log.touch()
        target.hardlink_to(log)
    summary = main_view(data, lobby=True)
    return route+"\n"+summary+"\n"


async def watch(root, library):
    import asyncio
    request = root/"launch"
    refresh = root/"refresh"
    while True:
        if refresh.exists():
            try:
                tmp = root/"career.tmp"
                tmp.write_text(career_text(library.controller.records_root))
                tmp.replace(root/"career")
            except (ValueError, OSError, sqlite3.Error) as error:
                print("Cannot refresh Career", error, flush=True)
            finally:
                refresh.unlink(missing_ok=True)
        if request.exists():
            choice = request.read_text().strip()
            request.unlink()
            try:
                result = prepare(root, library, choice)
            except (ValueError, OSError, sqlite3.Error) as error:
                print("Cannot prepare local Run", error, flush=True)
                result = "error"
            tmp = root/"route.tmp"
            tmp.write_text(result)
            tmp.replace(root/"route")
        await asyncio.sleep(.015)
