"""Native Linux quick play. The full lobby and quick play share the same launch path."""
import asyncio
import os
from pathlib import Path
import sys
import tempfile

from native.invite import object_library
from .config import load_prefs
from .modes import (CONTINUES_BY_DIFFICULTY, DIFFICULTIES, HEARTS_BY_LENGTH, LENGTHS,
                    default_config, to_classic_spec)


def quick_config(kind, mode, length, difficulty, style):
    if not ((kind == "couch" and style == "team") or
            (kind == "solo" and style in ("duel", "wave", "cpu"))):
        raise ValueError("Choose a local format")
    cfg = default_config(mode, length=length, difficulty=difficulty)
    cfg.update(partner_mode="cpu" if style == "cpu" else "none",
               solo_scaling="outnumbered" if style == "wave" else "1v1",
               roster="grid" if style in ("duel", "wave") else "doubles")
    return cfg


async def play(parent, kind, mode, length, difficulty, style):
    from .session import LauncherController
    virtual = os.environ.get("COOP_VIRTUAL") == "1"
    data = Path(os.environ["LAST_HEART_RECORDS_ROOT"]) if virtual else None
    controller = LauncherController(records_root=data, prefs_path=data/"prefs.json" if data else None)
    if not controller.env["ready"]:
        sys.exit(20)
    controller.play_kind = kind
    controller.config = quick_config(kind, mode, int(length), difficulty, style)
    spec = to_classic_spec(controller.config, mutual_models=controller.mutual_models, play_kind=kind)
    ai = controller._launch_ai(spec)
    controller.active_boss_tier = ai["boss_tier"]
    controller.active_heavy_ok = ai["heavy_ok"]
    os.environ["COOP_HOME_PARENT"] = str(int(parent))
    await controller._run_local_game(spec=spec)


async def game_menu(parent):
    # A seat change requires a new Arena pair. Keep the same desktop window
    # and pass only validated quick-play choices across the process boundary.
    while True:
        with tempfile.TemporaryDirectory(prefix="last-heart-menu-") as root:
            os.environ["COOP_FRONT_DIR"] = root
            try:
                await play(parent, "solo", "allstar", "13", "normal", "duel")
            finally:
                os.environ.pop("COOP_FRONT_DIR", None)
            request = Path(root) / "request"
            if not request.is_file():
                return
            args = request.read_text().strip().split()
            if len(args) == 1:
                sys.exit({"more": 10, "online": 11, "quit": 12}.get(args[0], 20))
        if (len(args) != 5 or args[1] not in ("allstar", "adventure", "roguelike", "bossrush")
                or args[2] not in {str(n) for n in LENGTHS} or args[3] not in DIFFICULTIES):
            sys.exit(20)
        await play(parent, *args)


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
        os.environ["COOP_VOLUME"] = str(prefs["volume"] if prefs["chimes"] else 0)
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
