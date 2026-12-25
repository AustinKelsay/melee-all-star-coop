"""Native Linux quick play. The full lobby and quick play share the same launch path."""
import asyncio
import os
from pathlib import Path
import sys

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


if __name__ == "__main__":
    if len(sys.argv) == 1:
        if os.environ.get("COOP_VIRTUAL") == "1":
            prefs = load_prefs(Path(os.environ["LAST_HEART_RECORDS_ROOT"]) / "prefs.json")
        else:
            prefs = load_prefs()
        os.environ["SDL_VIDEODRIVER"] = "x11"
        os.environ["COOP_VOLUME"] = str(prefs["volume"] if prefs["chimes"] else 0)
        hearts = [str(HEARTS_BY_LENGTH[n])+" Hearts" for n in LENGTHS]
        continues = [CONTINUES_BY_DIFFICULTY[d].split(" (")[0] for d in DIFFICULTIES]
        os.execl("build/last-heart-home", "last-heart-home", str(int(prefs["fullscreen"])),
                 *hearts, *continues)
    if sys.argv[2] in ("host", "join"):
        from .home_room import play_room
        asyncio.run(play_room(*sys.argv[1:]))
    else:
        asyncio.run(play(*sys.argv[1:]))
