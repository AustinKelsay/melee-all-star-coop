"""Local Run Library and save worker embedded in the visible Linux engine."""
import asyncio
import json
import os
from pathlib import Path
import sqlite3

from .config import _favorites, _preferences
from .continuous import begin_score, watch
from .game_library import GameLibrary, SETTINGS
from .home import career_text


def game_values(prefs):
    clean = _preferences(prefs)
    return {**{key: clean[key] for key in SETTINGS}, "favorites": _favorites(prefs.get("favorites"))}


class Profile:
    def __init__(self, data, prefs, models, front=None, display=None):
        self.front = front
        self.display = display or front
        self.records_root = data
        self.mutual_models = models
        self.prefs = game_values(prefs)
        self.arena = data/"records/arena"

    def publish(self, screen=False):
        if not self.front:
            return
        tmp = self.front/"audio.tmp"
        tmp.write_text(f"{self.prefs['volume']} {int(self.prefs['chimes'])}")
        tmp.replace(self.front/"audio")
        if screen:
            tmp = self.display/"fullscreen.tmp"
            tmp.write_text(str(int(self.prefs["fullscreen"])))
            tmp.replace(self.display/"fullscreen")

    def _save_prefs(self, **changes):
        clean = game_values({**self.prefs, **changes})
        path = self.records_root/"records/game.json"
        path.parent.mkdir(parents=True, exist_ok=True)
        tmp = path.with_suffix(".tmp")
        tmp.write_text(json.dumps(clean))
        tmp.replace(path)
        self.prefs = clean
        self.publish("fullscreen" in changes)


async def rooms(front, library):
    request = front/"join"
    while True:
        if request.exists():
            try:
                command = request.read_text()
                seat, spec, *_ = command.split()
                begin_score(front, library, spec, ("native", "guest")[int(seat)])
                request.replace(front/"online")
            except (ValueError, OSError, sqlite3.Error, IndexError):
                request.unlink(missing_ok=True)
                (front/"ended").touch()
        await asyncio.sleep(.02)


async def serve():
    front = Path("/tmp/front")
    prefs, models = json.loads((front/"initial").read_text())
    profile = Profile(Path("/profile"), prefs, models, front, Path("/tmp/display") if Path("/tmp/display").is_dir() else None)
    profile.publish()
    library = GameLibrary(profile)
    try:
        tmp = front/"career.tmp"
        tmp.write_text(career_text(profile.records_root))
        tmp.replace(front/"career")
    except (ValueError, OSError, sqlite3.Error):
        print("Career unavailable", flush=True)
    print(f"continuous: engine profile pid {os.getpid()}", flush=True)
    await asyncio.gather(library.watch(front), watch(front, library), rooms(front, library))
