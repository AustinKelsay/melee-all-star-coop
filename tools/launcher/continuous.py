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


def begin_score(root, library, spec, mode):
    from records import register
    target = root/"score"
    target.unlink(missing_ok=True)
    if os.environ.get("COOP_VIRTUAL") == "1" or not mode:
        return
    profile = library.controller
    data = profile.records_root
    arena = getattr(profile, "arena", data/"arena")
    arena.mkdir(parents=True, exist_ok=True)
    room = Path(tempfile.mkdtemp(dir=arena, prefix="play."))
    register(data, room, spec, mode)
    seat = room/("1" if mode == "guest" else "0")
    seat.mkdir()
    log = seat/"campaign.log"
    log.touch()
    if hasattr(profile, "arena"):
        # The profile and control directory are separate private mounts.
        target.symlink_to(log)
    else:
        target.hardlink_to(log)


def prepare(root, library, request):
    from records import main_view
    # Reuse the resolved seed. A restart always gets a new score log.
    route = library.last_route if request == "restart" else resolve(request, library)
    if not route:
        raise ValueError("No previous local Run")
    spec, fight, kind, *_ = route.split()
    mode = "solo" if kind == "solo" else "local"
    begin_score(root, library, spec, mode if fight == "0" else None)
    data = library.controller.records_root
    summary = main_view(data, lobby=True)
    library.last_route = route
    return route+"\n"+summary+"\n"


def next_sky(data):
    from records import career_summary, set_sky
    sky = career_summary(data)["sky"]
    unlocked = [item["id"] for item in sky["options"] if item["unlocked"]]
    index = (unlocked.index(sky["current"])+1) % len(unlocked)
    set_sky(data, unlocked[index])


async def watch(root, library):
    import asyncio
    request = root/"launch"
    refresh = root/"refresh"
    while True:
        if refresh.exists():
            try:
                if refresh.read_text() == "sky":
                    next_sky(library.controller.records_root)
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
