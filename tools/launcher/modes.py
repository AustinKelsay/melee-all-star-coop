"""Canonical 4-mode presets, plain-English customization, and live run summaries."""
from dataclasses import dataclass
import secrets

from native.invite import classic_settings

LENGTHS = (7, 13, 25)
DIFFICULTIES = ("easy", "normal", "hard", "veryhard")
RIVAL_STYLES = ("original", "competitive", "dynamic", "pro")
STAGE_POOLS = ("competitive", "curated", "home")
ITEM_MODES = ("off", "curated", "classic")
LINEUP_MODES = ("shuffle", "themed", "captains")
GOAL_MODES = ("off", "classic", "teamwork", "doubles")
FINALE_MODES = ("elite", "encore", "boss")

HEARTS_BY_LENGTH = {7: 2, 13: 3, 25: 5}
FOG_BY_LENGTH = {7: 1, 13: 2, 25: 3}
CONTINUES_BY_DIFFICULTY = {
    "easy": "Unlimited continues",
    "normal": "2 continues",
    "hard": "1 continue",
    "veryhard": "0 continues (one wipe ends the run)",
}
DIFFICULTY_LEVELS = {
    "easy": "Lv 1–6",
    "normal": "Lv 3–9",
    "hard": "Lv 5–9",
    "veryhard": "Lv 7–9",
}

LABELS = {
    "difficulty": {"easy": "Easy", "normal": "Normal", "hard": "Hard", "veryhard": "Very Hard"},
    "rivals": {
        "original": "Original",
        "competitive": "20XX Competitive",
        "dynamic": "Scaling Pro AI",
        "pro": "Full-Speed Pro AI",
    },
    "stages": {"competitive": "Competitive (5)", "curated": "Variety", "home": "Home Stages"},
    "items": {"off": "Off", "curated": "Light Items", "classic": "All Items"},
    "lineup": {"shuffle": "Standard", "themed": "Themed Duos", "captains": "Captains & Themed"},
    "goals": {"off": "Off", "classic": "Mixed", "teamwork": "Teamwork", "doubles": "Doubles"},
    "finale": {"elite": "Elite (2 stocks)", "encore": "Captain Finale (3 stocks)", "boss": "Boss Duo (4 stocks)"},
}

MODES = {
    "allstar": {
        "id": "allstar",
        "name": "All-Star",
        "featured": True,
        "tagline": "Take on the roster. Expect surprises.",
        "campaign": "classic",
        "career": True,
        "defaults": {
            "stages": "curated",
            "rivals": "dynamic",
            "items": "curated",
            "lineup": "captains",
            "goals": "classic",
            "finale": "boss",
        },
    },
    "doubles": {
        "id": "doubles",
        "name": "Doubles",
        "featured": False,
        "tagline": "Competitive stages. Pure team fights.",
        "campaign": "classic",
        "career": True,
        "defaults": {
            "stages": "competitive",
            "rivals": "dynamic",
            "items": "off",
            "lineup": "shuffle",
            "goals": "doubles",
            "finale": "elite",
        },
    },
    "adventure": {
        "id": "adventure",
        "name": "Adventure",
        "featured": False,
        "tagline": "Choose your path. Risk it for Hearts.",
        "campaign": "adventure",
        "career": False,
        "defaults": {
            "stages": "curated",
            "rivals": "dynamic",
            "items": "curated",
            "lineup": "captains",
            "goals": "teamwork",
            "finale": "encore",
        },
    },
    "roguelike": {
        "id": "roguelike",
        "name": "Roguelike",
        "featured": False,
        "tagline": "Earn coins. Build your team. Break the game.",
        "campaign": "roguelike",
        "career": False,
        "defaults": {
            "stages": "curated",
            "rivals": "dynamic",
            "items": "curated",
            "lineup": "captains",
            "goals": "classic",
            "finale": "boss",
        },
    },
}


def default_config(mode_id: str = "allstar", *, length: int = 13, difficulty: str = "normal") -> dict:
    mode = MODES.get(mode_id, MODES["allstar"])
    cfg = {
        "mode": mode["id"],
        "length": length if length in LENGTHS else 13,
        "difficulty": difficulty if difficulty in DIFFICULTIES else "normal",
        "seed": "random",
        "walk": True,
        "roster": "grid",
        "practice_fight": 0,
        "partner": 20,
        "partner_level": "pro",
    }
    cfg.update(mode["defaults"])
    return cfg


def normalize_config(raw: dict | None) -> dict:
    raw = raw if isinstance(raw, dict) else {}
    mode_id = raw.get("mode", "allstar")
    if mode_id not in MODES:
        mode_id = "allstar"
    base = default_config(mode_id)
    try:
        length = int(raw.get("length", base["length"]))
    except (TypeError, ValueError):
        length = base["length"]
    base["length"] = length if length in LENGTHS else base["length"]

    for key, allowed in (
        ("difficulty", DIFFICULTIES),
        ("stages", STAGE_POOLS),
        ("rivals", RIVAL_STYLES),
        ("items", ITEM_MODES),
        ("lineup", LINEUP_MODES),
        ("goals", GOAL_MODES),
        ("finale", FINALE_MODES),
    ):
        val = raw.get(key, base[key])
        if val in allowed:
            base[key] = val

    seed = str(raw.get("seed", "random")).strip().lower()
    if seed in ("", "random"):
        base["seed"] = "random"
    elif seed.isdigit() and int(seed) < 2**32:
        base["seed"] = str(int(seed))
    else:
        base["seed"] = "random"

    base["walk"] = bool(raw.get("walk", True))
    base["roster"] = "doubles" if raw.get("roster") in ("doubles", "native") else "grid"
    try:
        pf = int(raw.get("practice_fight", 0))
    except (TypeError, ValueError):
        pf = 0
    base["practice_fight"] = pf if 0 <= pf <= base["length"] else 0

    try:
        partner = int(raw.get("partner", 20))
    except (TypeError, ValueError):
        partner = 20
    base["partner"] = partner if 0 <= partner <= 25 else 20

    plevel = raw.get("partner_level", "pro")
    if str(plevel).lower() == "pro":
        base["partner_level"] = "pro"
    else:
        try:
            lvl = int(plevel)
            base["partner_level"] = lvl if 1 <= lvl <= 9 else 7
        except (TypeError, ValueError):
            base["partner_level"] = 7
    return base


def effective_ai_token(rivals: str, mutual_models: int) -> str:
    """Map user-facing Rivals choice + mutual model pack level (0/1/2) to canonical AI token."""
    if rivals == "original":
        return "vanilla"
    if rivals == "competitive":
        return "competitive"
    if mutual_models <= 0:
        return "competitive"
    if rivals == "pro":
        return "pro+" if mutual_models >= 2 else "pro"
    return "adaptive+" if mutual_models >= 2 else "adaptive"


def to_classic_spec(config: dict, *, mutual_models: int = 1, resolve_seed: bool = True) -> str:
    cfg = normalize_config(config)
    mode = MODES[cfg["mode"]]
    seed = cfg["seed"]
    if resolve_seed and seed == "random":
        seed = str(secrets.randbits(32))
    ai = effective_ai_token(cfg["rivals"], mutual_models)
    parts = [
        str(cfg["length"]),
        cfg["difficulty"],
        seed,
        cfg["stages"],
        ai,
        cfg["items"],
        cfg["lineup"],
        cfg["goals"],
        cfg["finale"],
    ]
    if mode["campaign"] in ("adventure", "roguelike"):
        parts.append(mode["campaign"])
    return classic_settings("-".join(parts), generate=resolve_seed)


def customized_fields(config: dict) -> list[dict]:
    cfg = normalize_config(config)
    defaults = MODES[cfg["mode"]]["defaults"]
    diffs = []
    for key in ("stages", "rivals", "items", "lineup", "goals", "finale"):
        if cfg[key] != defaults[key]:
            diffs.append({
                "key": key,
                "value": cfg[key],
                "label": LABELS[key][cfg[key]],
            })
    return diffs


def summarize(config: dict, *, mutual_models: int = 1) -> dict:
    cfg = normalize_config(config)
    mode = MODES[cfg["mode"]]
    diffs = customized_fields(cfg)
    hearts = HEARTS_BY_LENGTH[cfg["length"]]
    fog = FOG_BY_LENGTH[cfg["length"]]
    continues = CONTINUES_BY_DIFFICULTY[cfg["difficulty"]]
    levels = DIFFICULTY_LEVELS[cfg["difficulty"]]
    ai_token = effective_ai_token(cfg["rivals"], mutual_models)

    if ai_token in ("adaptive+", "pro+"):
        ai_note = "6 neural-net PRO fighters (Fox, Falco, Marth, Yoshi, Luigi, Sheik) + 20XX"
    elif ai_token in ("adaptive", "pro"):
        ai_note = "4 neural-net PRO fighters (Fox, Falco, Marth, Yoshi) + 20XX"
    elif ai_token == "vanilla":
        ai_note = "Original Melee CPUs"
    else:
        ai_note = "20XX competitive CPUs"
        if cfg["rivals"] in ("dynamic", "pro") and mutual_models == 0:
            ai_note += " (Pro AI pack not installed on both PCs)"

    bullets = [
        f"{hearts} shared Hearts · {continues} · Enemies {levels}",
        ai_note,
        f"Items: {LABELS['items'][cfg['items']]} · Stages: {LABELS['stages'][cfg['stages']]} · Finale: {LABELS['finale'][cfg['finale']]}",
    ]
    if cfg["lineup"] == "captains":
        bullets.append("Every 3rd fight features a 2-stock Captain duo.")
    elif cfg["lineup"] == "themed":
        bullets.append("Every 3rd fight features a boosted themed duo.")
    if mode["campaign"] == "adventure":
        bullets.append("Branching risk/reward forks before even fights.")
    elif mode["campaign"] == "roguelike":
        bullets.append("Shared coins, shops, Star Forge relics & run upgrades.")

    return {
        "mode": mode["id"],
        "modeName": mode["name"],
        "edited": bool(diffs),
        "editedChips": [d["label"] for d in diffs],
        "headline": f"{mode['name']}{' ✎' if diffs else ''} · {cfg['length']} Fights · {LABELS['difficulty'][cfg['difficulty']]}",
        "hearts": hearts,
        "fogAhead": fog,
        "continues": continues,
        "levels": levels,
        "career": mode["career"],
        "aiToken": ai_token,
        "bullets": bullets,
    }


def catalog_payload() -> dict:
    return {
        "modes": list(MODES.values()),
        "lengths": list(LENGTHS),
        "difficulties": [{"id": d, "label": LABELS["difficulty"][d], "levels": DIFFICULTY_LEVELS[d], "continues": CONTINUES_BY_DIFFICULTY[d]} for d in DIFFICULTIES],
        "options": {
            key: [{"id": k, "label": v} for k, v in mapping.items()]
            for key, mapping in LABELS.items()
            if key != "difficulty"
        },
    }
