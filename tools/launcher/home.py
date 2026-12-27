"""Native Linux quick play. The full lobby and quick play share the same launch path."""
import asyncio
import os
from pathlib import Path
import socket
import sys
import tempfile

from native.invite import object_library
from .config import load_prefs
from .modes import (CONTINUES_BY_DIFFICULTY, DIFFICULTIES, HEARTS_BY_LENGTH, ITEM_MODES, LAUNCH_MODES, LENGTHS, SPECIAL_MODES,
                    default_config, to_classic_spec)


def quick_config(kind, mode, length, difficulty, style, modifiers="0000"):
    if not ((kind == "couch" and style == "team") or
            (kind == "solo" and style in ("duel", "wave", "cpu"))):
        raise ValueError("Choose a local format")
    cfg = default_config(mode, length=length, difficulty=difficulty)
    cfg.update(partner_mode="cpu" if style == "cpu" else "none",
               solo_scaling="outnumbered" if style == "wave" else "1v1",
               roster="grid" if style in ("duel", "wave") else "doubles")
    choices = {
        "items": ITEM_MODES,
        "friendly_fire": (False, True),
        "launch": LAUNCH_MODES,
        "special": SPECIAL_MODES,
    }
    if len(modifiers) != 4 or not modifiers.isascii() or not modifiers.isdigit():
        raise ValueError("Invalid advanced rules")
    for (key, options), digit in zip(choices.items(), modifiers):
        if int(digit) > len(options):
            raise ValueError("Unknown advanced rule")
        if int(digit):
            cfg[key] = options[int(digit)-1]
    return cfg


def career_text(root):
    """Only local display values enter the menu, never Run codes or record paths."""
    from records import CAMPAIGNS, CAMPAIGN_LABELS, MEDAL_BITS, career_summary
    data = career_summary(root)
    mask = sum(1 << bit for bit, medal in zip(MEDAL_BITS, data["medals"]) if medal["earned"])
    mask |= sum(64 << i for i, f in enumerate(data["finales"]) if f["cleared"])
    totals = data["totals"]
    unlocked = sum(sky["unlocked"] for sky in data["sky"]["options"])
    rows = [f"{mask} {data['clearWall']['mask']} {unlocked}",
            "{runs} Runs     /     {wins} fights won     /     {clears} clears".format(**totals)]
    for name, label in zip(CAMPAIGNS, CAMPAIGN_LABELS):
        rows.append(label+"     /     {runs} Runs     {wins} wins     {clears} clears".format(**data["byMode"][name]))
    rows.append("    /    ".join(f["name"] for f in data["finales"] if f["cleared"]) or "No finales cleared yet")
    rows.append("Sky    /    "+data["sky"]["options"][data["sky"]["current"]]["name"])
    for i, sky in enumerate(data["sky"]["options"]):
        state = "Active" if i == data["sky"]["current"] else "Unlocked" if sky["unlocked"] else sky["unlockHint"]
        rows.append(sky["name"]+"    /    "+state)
    for run in data["recentRuns"][:5]:
        card = run["runCard"]
        rows.append("{modeName}   {difficulty}   {wins}/{length}   {outcome}   Seed {seed}".format(**card))
    return "\n".join(rows)+"\n"


async def play(parent, kind, mode, length, difficulty, style, modifiers="0000", *, practice_fight=0, config=None, room=None):
    from .session import LauncherController
    virtual = os.environ.get("COOP_VIRTUAL") == "1"
    data = Path(os.environ["LAST_HEART_RECORDS_ROOT"]) if virtual else None
    controller = LauncherController(records_root=data, prefs_path=data/"prefs.json" if data else None)
    if not controller.env["ready"]:
        sys.exit(20)
    front = os.environ.get("COOP_FRONT_DIR")
    controller.play_kind = kind
    controller.config = config or quick_config(kind, mode, int(length), difficulty, style, modifiers)
    spec = to_classic_spec(controller.config, mutual_models=controller.mutual_models, play_kind=kind)
    ai = controller._launch_ai(spec)
    controller.active_boss_tier = ai["boss_tier"]
    controller.active_heavy_ok = ai["heavy_ok"]
    os.environ["COOP_HOME_PARENT"] = str(int(parent))
    if not front:
        await controller._run_local_game(spec=spec, practice_fight=practice_fight)
        return
    from .game_library import GameLibrary
    library = GameLibrary(controller)
    from .continuous import watch
    if room:
        from .game_profile import game_values
        import json
        (Path(front)/"initial").write_text(json.dumps([game_values(controller.prefs), controller.mutual_models]))
        room.pipe, controller.session_endpoint = socket.socketpair(type=socket.SOCK_DGRAM)
        room.pipe.setblocking(False)

    async def fallback():
        # The launch script declares ownership before either console starts.
        root = Path(front)
        while not (root/"embedded").exists():
            if any((root/name).exists() for name in ("action", "launch", "refresh")):
                await asyncio.gather(library.watch(root), watch(root, library))
                return
            await asyncio.sleep(.04)

    bridge = asyncio.create_task(fallback())
    try:
        await controller._run_local_game(spec=spec, practice_fight=practice_fight)
    finally:
        if room:
            if (Path(front)/"embedded").exists():
                await room.close()
            room.pipe.close()
            controller.session_endpoint.close()
        bridge.cancel()
        await asyncio.gather(bridge, return_exceptions=True)
    return library.selection


async def game_menu(parent):
    # Older builds return a handoff request after the private game exits.
    from .home_room import EngineRoom
    room = EngineRoom()
    try:
        while True:
            from .config import LOCAL
            data = Path(os.environ["LAST_HEART_RECORDS_ROOT"]) if os.environ.get("COOP_VIRTUAL") == "1" else LOCAL
            data.mkdir(parents=True, exist_ok=True)
            with tempfile.TemporaryDirectory(dir=data, prefix="last-heart-menu-") as root:
                os.environ["COOP_FRONT_DIR"] = root
                bridge = asyncio.create_task(room.watch(Path(root)))
                try:
                    selection = await play(parent, "solo", "allstar", "13", "normal", "duel", room=room)
                finally:
                    os.environ.pop("COOP_FRONT_DIR", None)
                    bridge.cancel()
                    await asyncio.gather(bridge, return_exceptions=True)
                request = Path(root) / "request"
                if not request.is_file():
                    return
                args = request.read_text().strip().split()
                if args == ["library"] and selection:
                    from .modes import MODES
                    kind, cfg = selection
                    fight = cfg["practice_fight"] if MODES[cfg["mode"]]["campaign"] == "classic" else 0
                    await play(parent, kind, cfg["mode"], cfg["length"], cfg["difficulty"], "duel",
                               config=cfg, practice_fight=fight)
                    continue
                if args == ["paired"]:
                    await room.handoff()
                    continue
                if len(args) == 1:
                    sys.exit({"more": 10, "online": 11, "quit": 12}.get(args[0], 20))
            if len(args) == 5 and args[0] == "practice":
                _, number, length, difficulty, style = args
                if (length not in {str(n) for n in LENGTHS} or difficulty not in DIFFICULTIES
                        or number not in {str(i+1) for i in range(int(length))}):
                    sys.exit(20)
                await play(parent, "couch" if style == "team" else "solo", "allstar",
                           length, difficulty, style, practice_fight=int(number))
                continue
            if (len(args) not in (5, 6) or args[1] not in ("allstar", "adventure", "roguelike", "bossrush")
                    or args[2] not in {str(n) for n in LENGTHS} or args[3] not in DIFFICULTIES):
                sys.exit(20)
            await play(parent, *args)
    finally:
        await room.close()

if __name__ == "__main__":
    if len(sys.argv) == 1:
        if os.environ.get("COOP_VIRTUAL") == "1":
            prefs = load_prefs(Path(os.environ["LAST_HEART_RECORDS_ROOT"]) / "prefs.json")
        else:
            prefs = load_prefs()
        if (os.environ.get("COOP_VIRTUAL") != "1" and os.environ.get("COOP_STAGE_OBJECTS") != "0"
                and object_library(Path.cwd(), sys.platform)):
            os.environ.setdefault("COOP_GAME_MENU", "1")
        os.environ["SDL_VIDEODRIVER"] = "x11"
        os.environ["COOP_VOLUME"] = str(prefs["volume"])
        hearts = [str(HEARTS_BY_LENGTH[n])+" Hearts" for n in LENGTHS]
        continues = [CONTINUES_BY_DIFFICULTY[d].split(" (")[0] for d in DIFFICULTIES]
        os.execl("build/last-heart-home", "last-heart-home", str(int(prefs["fullscreen"])),
                 *hearts, *continues)
    if sys.argv[2] == "front":
        asyncio.run(game_menu(sys.argv[1]))
    elif sys.argv[2] in ("host", "join"):
        from .home_room import play_room
        asyncio.run(play_room(*sys.argv[1:]))
    else:
        asyncio.run(play(*sys.argv[1:]))
