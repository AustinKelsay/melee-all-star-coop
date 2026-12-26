"""Persistent user preferences, native OS ISO file picker, and environment detection."""
import json
import math
import os
from pathlib import Path
import shutil
import subprocess
import sys

from arena_friend import DISC, VERIFY_CACHE, verify
from native import preflight, pro_ai
from native.invite import version

from .modes import LABELS, MODES, normalize_config

ROOT = Path(__file__).resolve().parents[2]
LOCAL = ROOT / ".local"
PREFS_PATH = LOCAL / "launcher-prefs.json"
DEFAULT_PREFS = {"fullscreen": False, "lan": False, "chimes": True, "volume": 35, "heavy_ai": "auto"}
DEFAULT_SIGNAL_URL = os.getenv("LAST_HEART_SIGNAL_URL", "https://last-heart-signal.vercel.app").strip()
DEFAULT_UPDATE_URL = "https://api.github.com/repos/AustinKelsay/melee-all-star-coop/releases/latest"


def _preferences(data: dict) -> dict:
    values = {key: data.get(key, default) for key, default in DEFAULT_PREFS.items()}
    heavy = values.pop("heavy_ai")
    if heavy not in ("on", "off", "auto"):
        heavy = "auto"
    bench = data.get("ai_bench")
    if (not isinstance(bench, dict) or type(bench.get("heavySafe")) is not bool
            or type(bench.get("testedAt")) is not int or bench["testedAt"] <= 0
            or not all(type(bench.get(key)) in (int, float) and 0 < bench[key] < math.inf
                       for key in ("ms", "p95Ms"))):
        bench = None
    else:
        bench = {k: bench[k] for k in ("ms", "p95Ms", "heavySafe", "testedAt", "heavyTested") if k in bench}
        bench["heavySafe"] &= (bench.get("heavyTested") is True
                               and pro_ai.heavy_safe(bench["ms"], bench["p95Ms"]))
    allow = heavy == "on" or (heavy == "auto" and bool(bench and bench["heavySafe"]))
    volume = values.pop("volume")
    try:
        # Reject booleans and fractional values even though int() would coerce them.
        volume = max(0, min(100, int(str(volume))))
    except ValueError:
        volume = DEFAULT_PREFS["volume"]
    return {"heavy_ai": heavy, "ai_bench": bench, "allow_heavy_ai": allow,
            "volume": volume, **{key: bool(value) for key, value in values.items()}}


def _favorites(raw) -> list[dict]:
    slots = []
    for entry in raw[:3] if isinstance(raw, list) else ():
        if not isinstance(entry, dict) or not isinstance(entry.get("config"), dict):
            slots.append({})  # Never shift a later favorite into an empty slot.
            continue
        cfg = normalize_config(entry["config"])
        name = entry.get("name")
        name = " ".join(name.split())[:40] if isinstance(name, str) else ""
        if not name:
            name = f"{MODES[cfg['mode']]['name']} · {cfg['length']} · {LABELS['difficulty'][cfg['difficulty']]}"
        slots.append({"name": name, "config": cfg})
    while slots and not slots[-1]:
        slots.pop()
    return slots


def load_prefs(path: Path = PREFS_PATH) -> dict:
    data = {}
    if path.is_file():
        try:
            loaded = json.loads(path.read_text(encoding="utf-8"))
            if isinstance(loaded, dict):
                data = loaded
        except (OSError, json.JSONDecodeError):
            data = {}
    # The game can change only these fields. Keep paths, network endpoints
    # and machine diagnostics in the desktop preferences outside its mount.
    game = path.parent/"records/game.json"
    if game.is_file():
        try:
            values = json.loads(game.read_text())
            if isinstance(values, dict):
                data.update({k: values[k] for k in (*DEFAULT_PREFS, "favorites") if k in values})
        except (OSError, ValueError):
            pass
    disc = str(data.get("disc", "")).strip()
    if not disc:
        default_disc = LOCAL / "disc.iso"
        if default_disc.is_file():
            disc = str(default_disc.resolve())
    signal_url = str(data.get("signal_url", DEFAULT_SIGNAL_URL)).strip().rstrip("/")
    # Pre-v4.1 installs always saved partner_level without partner_mode; upgrade
    # their active lobby to True Solo while preserving explicitly saved favorites.
    raw_config = data.get("config")
    if isinstance(raw_config, dict) and "partner_mode" not in raw_config:
        raw_config = {**raw_config, "partner_mode": "none"}
    return {
        "disc": disc,
        "signal_url": signal_url,
        "update_url": str(data.get("update_url", os.getenv("LAST_HEART_UPDATE_URL", DEFAULT_UPDATE_URL))).strip(),
        **_preferences(data),
        "favorites": _favorites(data.get("favorites")),
        "config": normalize_config(raw_config),
    }


def save_prefs(prefs: dict, path: Path = PREFS_PATH) -> dict:
    clean = {
        "disc": str(prefs.get("disc", "")).strip(),
        "signal_url": str(prefs.get("signal_url", "")).strip().rstrip("/"),
        "update_url": str(prefs.get("update_url", "")).strip(),
        **_preferences(prefs),
        "favorites": _favorites(prefs.get("favorites")),
        "config": normalize_config(prefs.get("config")),
    }
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_suffix(".tmp")
    tmp.write_text(json.dumps(clean, indent=2), encoding="utf-8")
    tmp.replace(path)
    # The full preferences now include the game's latest edits.
    (path.parent/"records/game.json").unlink(missing_ok=True)
    return clean


def model_base() -> Path:
    if sys.platform == "win32":
        from native.windows import GAME
        return GAME
    return pro_ai.CACHE


def detect_models() -> int:
    """Return 0 (none), 1 (base 4 neural-net fighters), or 2 (Plus 7 fighters)."""
    try:
        return pro_ai.ready("", model_base(), windows=sys.platform == "win32", optional=True, cached=True)
    except Exception:
        return 0


def check_disc(disc_path: str) -> dict:
    if not disc_path:
        return {"ok": False, "path": "", "message": "Select your clean Melee NTSC 1.02 ISO"}
    p = Path(disc_path).expanduser()
    if not p.is_file():
        return {"ok": False, "path": str(p), "message": "ISO file not found"}
    try:
        verify(p, DISC, "Disc", cache=VERIFY_CACHE)
        return {"ok": True, "path": str(p.resolve()), "message": "Melee NTSC 1.02 verified"}
    except Exception as exc:
        return {"ok": False, "path": str(p), "message": str(exc)}


def check_environment(disc_path: str) -> dict:
    build = version()
    stamp_path = preflight.build_stamp(ROOT)
    build_ok = stamp_path.is_file() and stamp_path.read_text(encoding="utf-8").strip() == build
    game_dir = LOCAL / "arena/MeleeUnlocked-1.0.70"
    if sys.platform == "win32":
        game_ok = (game_dir / "melee_source.exe").is_file() and (game_dir / "melee_game.dll").is_file() and (game_dir / "Sys").is_dir()
        needs_first_setup = not game_ok and (ROOT / "host.exe").is_file()
    else:
        game_ok = (LOCAL / "host/port/linux/full/melee_source").is_file() and (game_dir / "melee_game.so").is_file() and (game_dir / "Sys").is_dir()
        needs_first_setup = False
    models = detect_models()
    core = bool(models and pro_ai.boss_ready(cached=True))
    full = core and pro_ai.boss_plus_ready(cached=True)
    adapter_state = preflight.adapter()
    disc = check_disc(disc_path)
    return {
        "platform": sys.platform,
        "build": build,
        "buildOk": build_ok,
        "gameOk": game_ok,
        "needsFirstSetup": needs_first_setup,
        "models": models,
        "boss_models": core,
        "boss_plus_models": full,
        "boss_tier": 2 if full else int(core),
        "modelsLabel": (
            "7 Neural-Net Fighters (Fox, Falco, Marth, Yoshi, Luigi, Sheik, Captain Falcon)" if models >= 2
            else "4 Neural-Net Fighters (Fox, Falco, Marth, Yoshi)" if models == 1
            else "20XX CPUs only (Pro AI pack not installed)"
        ),
        "adapter": adapter_state,
        "disc": disc,
        "ready": bool(build_ok and (game_ok or needs_first_setup) and disc["ok"]),
    }


def pick_iso_dialog(initial_dir: str = "") -> str | None:
    """Open a native OS file picker without requiring Tkinter."""
    if sys.platform == "win32":
        import ctypes
        from ctypes import wintypes

        class OPENFILENAMEW(ctypes.Structure):
            _fields_ = [
                ("lStructSize", wintypes.DWORD),
                ("hwndOwner", wintypes.HWND),
                ("hInstance", wintypes.HINSTANCE),
                ("lpstrFilter", wintypes.LPCWSTR),
                ("lpstrCustomFilter", wintypes.LPWSTR),
                ("nMaxCustFilter", wintypes.DWORD),
                ("nFilterIndex", wintypes.DWORD),
                ("lpstrFile", wintypes.LPWSTR),
                ("nMaxFile", wintypes.DWORD),
                ("lpstrFileTitle", wintypes.LPWSTR),
                ("nMaxFileTitle", wintypes.DWORD),
                ("lpstrInitialDir", wintypes.LPCWSTR),
                ("lpstrTitle", wintypes.LPCWSTR),
                ("Flags", wintypes.DWORD),
                ("nFileOffset", wintypes.WORD),
                ("nFileExtension", wintypes.WORD),
                ("lpstrDefExt", wintypes.LPCWSTR),
                ("lCustData", wintypes.LPARAM),
                ("lpfnHook", wintypes.LPVOID),
                ("lpTemplateName", wintypes.LPCWSTR),
                ("pvReserved", wintypes.LPVOID),
                ("dwReserved", wintypes.DWORD),
                ("FlagsEx", wintypes.DWORD),
            ]

        buf = ctypes.create_unicode_buffer(32768)
        ofn = OPENFILENAMEW()
        ofn.lStructSize = ctypes.sizeof(OPENFILENAMEW)
        ofn.lpstrFilter = "GameCube ISO (*.iso;*.gcm)\0*.iso;*.gcm\0All Files (*.*)\0*.*\0\0"
        ofn.lpstrFile = ctypes.cast(buf, wintypes.LPWSTR)
        ofn.nMaxFile = 32768
        ofn.lpstrTitle = "Select your clean Super Smash Bros. Melee (NTSC 1.02) ISO"
        ofn.lpstrInitialDir = initial_dir or None
        ofn.Flags = 0x00080000 | 0x00001000 | 0x00000008  # EXPLORER | FILEMUSTEXIST | NOCHANGEDIR
        if ctypes.windll.comdlg32.GetOpenFileNameW(ctypes.byref(ofn)):
            return buf.value
        return None

    for cmd in (
        ["zenity", "--file-selection", "--title=Select Melee NTSC 1.02 ISO", "--file-filter=GameCube ISO | *.iso *.gcm"],
        ["kdialog", "--getopenfilename", initial_dir or str(Path.home()), "*.iso *.gcm|GameCube ISO"],
    ):
        if shutil.which(cmd[0]):
            res = subprocess.run(cmd, capture_output=True, text=True)
            if res.returncode == 0 and res.stdout.strip():
                return res.stdout.strip()
            return None
    return None
