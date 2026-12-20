"""Canonical mode presets, plain-English customization, and live run summaries."""
import base64
from datetime import date, datetime, timezone
import hashlib
import secrets
import zlib

from native.invite import BOSS_MODES, PRO_SPEEDS, LAUNCH_MODES, classic_settings, local_settings, modifier_token
from records import FIGHTERS as PARTNERS

SOLO_SCALINGS = ("1v1", "outnumbered")
LENGTHS = (7, 13, 25)
DIFFICULTIES = ("easy", "normal", "hard", "veryhard")
TRAINED_RIVALS = ("dynamic", "adaptive", "pro")
# Append-only Run Code choices. A recorded base roster must survive a Plus upgrade.
RIVAL_STYLES = ("original", "competitive", *TRAINED_RIVALS, "progressive",
                "dynamic_base", "adaptive_base", "pro_base")
STAGE_POOLS = ("competitive", "curated", "home", "variety", "chaos")
ITEM_MODES = ("off", "scrambles", "curated", "classic")
SPECIAL_MODES = ("off", "occasional", "mixed", "frequent")
TWISTS = ("giant", "metal", "tiny_swarm", "item_scramble", "enrage", "blitz", "hyper")  # Bit order in campaign::Twist
SPECIAL_TARGETS = {"occasional": (1, 3, 6), "mixed": (2, 5, 10), "frequent": (3, 7, 13)}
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
        "dynamic": "Dynamic Pro AI",
        "adaptive": "Scaling Pro AI",
        "pro": "Full-Speed Pro AI",
        "progressive": "Progressive CPUs",
        "dynamic_base": "Dynamic Pro AI · Base 4",
        "adaptive_base": "Scaling Pro AI · Base 4",
        "pro_base": "Full-Speed Pro AI · Base 4",
    },
    "stages": {"competitive": "Competitive (5)", "curated": "Four-Stage Mix", "variety": "Classic Variety",
               "chaos": "Classic Chaos", "home": "Home Stages"},
    "boss_mode": {"off": "Off", "bosses": "Bosses Only", "all": "All Eligible"},
    "pro_speed": {"standard": "Standard", "chill": "Chill", "fast": "Fast"},
    "friendly_fire": {True: "On", False: "Off"},
    "launch": {"standard": "Standard 1.0x", "spicy": "Spicy 1.25x", "party": "Launch Party 1.5x"},
    "special": {"off": "Off", "occasional": "Occasional", "mixed": "Mixed", "frequent": "Frequent"},
    "twists": {"giant": "Giant Fighters", "metal": "Metal Rivals", "tiny_swarm": "Tiny Swarms",
               "item_scramble": "Item Scrambles", "enrage": "Enrage (Mid-Match Speedup)",
               "blitz": "High-% Blitz", "hyper": "Hyper Brawl"},
    "items": {"off": "Off", "scrambles": "Scrambles Only", "curated": "Light Items", "classic": "All Items"},
    "lineup": {"shuffle": "Standard", "themed": "Themed Duos", "captains": "Captains & Themed"},
    "goals": {"off": "Off", "classic": "Mixed", "teamwork": "Teamwork", "doubles": "Doubles"},
    "finale": {"elite": "Elite (2 stocks)", "encore": "Encore (3 stocks)", "boss": "Boss Duo (4 stocks)"},
}

MODES = {
    "allstar": {
        "id": "allstar",
        "name": "All-Star",
        "featured": True,
        "tagline": "Face the roster with special fights.",
        "campaign": "classic",
        "career": True,
        "defaults": {
            "stages": "variety",
            "rivals": "dynamic",
            "special": "mixed",
            "twists": TWISTS,
            "items": "scrambles",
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
            "special": "off",
            "twists": tuple(t for t in TWISTS if t != "item_scramble"),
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
        "tagline": "Choose a safe path or fight for Hearts.",
        "campaign": "adventure",
        "career": True,
        "defaults": {
            "stages": "curated",
            "rivals": "dynamic",
            "special": "off",
            "twists": TWISTS,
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
        "tagline": "Spend shared coins on upgrades for this Run.",
        "campaign": "roguelike",
        "career": True,
        "defaults": {
            "stages": "curated",
            "rivals": "dynamic",
            "special": "off",
            "twists": TWISTS,
            "items": "curated",
            "lineup": "captains",
            "goals": "classic",
            "finale": "boss",
        },
    },
    "bossrush": {
        "id": "bossrush",
        "name": "Boss Rush",
        "featured": False,
        "tagline": "Skip filler fights. Straight to Captains and Boss Duos.",
        "campaign": "bossrush",
        "career": True,
        "defaults": {
            "length": 7,
            "stages": "competitive",
            "rivals": "dynamic",
            "special": "off",
            "twists": tuple(t for t in TWISTS if t != "item_scramble"),
            "items": "off",
            "lineup": "captains",
            "goals": "classic",
            "finale": "boss",
            "boss_mode": "all",
        },
    },
}


COMMON_RULES = {"boss_mode": "bosses", "pro_speed": "standard", "friendly_fire": True, "launch": "standard"}


def default_config(mode_id: str = "allstar", *, length: int | None = None, difficulty: str = "normal") -> dict:
    mode = MODES.get(mode_id, MODES["allstar"])
    cfg = {
        "mode": mode["id"],
        "length": 13,
        "difficulty": difficulty if difficulty in DIFFICULTIES else "normal",
        "seed": "random",
        "walk": True,
        **COMMON_RULES,
        "roster": "doubles",
        "practice_fight": 0,
        "partner": 20,
        "partner_level": 7,
        "partner_mode": "none",
        "solo_scaling": "1v1",
    }
    cfg.update(mode["defaults"])
    if length in LENGTHS:
        cfg["length"] = length
    cfg["twists"] = list(cfg["twists"])
    return cfg


def available_twists(cfg: dict, mutual_models: int = 1, *, include_dormant=False) -> list[str]:
    trained = (mutual_models > 0 and cfg["rivals"].removesuffix("_base") in TRAINED_RIVALS
               and (include_dormant or cfg["stages"] != "chaos"))
    return [t for t in TWISTS if (t != "item_scramble" or cfg["items"] != "off")
            and (t != "enrage" or trained)]


def normalize_config(raw: dict | None) -> dict:
    raw = raw if isinstance(raw, dict) else {}
    mode_id = raw.get("mode", "allstar")
    if not isinstance(mode_id, str) or mode_id not in MODES:
        mode_id = "allstar"
    base = default_config(mode_id)
    try:
        length = int(raw.get("length", base["length"]))
    except (TypeError, ValueError, OverflowError):
        length = base["length"]
    base["length"] = length if length in LENGTHS else base["length"]

    for key, allowed in (
        ("difficulty", DIFFICULTIES),
        ("partner_mode", ("none", "cpu", "pro")),
        ("solo_scaling", SOLO_SCALINGS),
        ("stages", STAGE_POOLS),
        ("rivals", RIVAL_STYLES),
        ("items", ITEM_MODES),
        ("special", SPECIAL_MODES),
        ("launch", LAUNCH_MODES),
        ("boss_mode", BOSS_MODES),
        ("pro_speed", PRO_SPEEDS),
        ("lineup", LINEUP_MODES),
        ("goals", GOAL_MODES),
        ("finale", FINALE_MODES),
    ):
        val = raw.get(key, base[key])
        if val in allowed:
            base[key] = val

    # Match the fixed lineup and finale in the engine’s Boss Rush route.
    if mode_id == "bossrush":
        for key in ("lineup", "finale"):
            base[key] = MODES[mode_id]["defaults"][key]

    chosen = raw.get("twists")
    if not isinstance(chosen, list):
        chosen = TWISTS
    # Keep Enrage selected for Chaos presets. Only the actual encounter mask
    # depends on whether a stage pool can spawn trained rivals before the finale.
    base["twists"] = [t for t in available_twists(base, include_dormant=True) if t in chosen]

    seed = str(raw.get("seed", "random")).strip().lower()
    if seed in ("", "random"):
        base["seed"] = "random"
    elif len(seed) <= 10 and seed.isascii() and seed.isdigit() and int(seed) < 2**32:
        base["seed"] = str(int(seed))
    else:
        base["seed"] = "random"

    if isinstance(raw.get("friendly_fire"), bool):
        base["friendly_fire"] = raw["friendly_fire"]
    base["walk"] = bool(raw.get("walk", True))
    base["roster"] = "grid" if raw.get("roster") == "grid" else "doubles"
    try:
        pf = int(raw.get("practice_fight", 0))
    except (TypeError, ValueError, OverflowError):
        pf = 0
    base["practice_fight"] = pf if 0 <= pf <= base["length"] else 0

    try:
        partner = int(raw.get("partner", 20))
    except (TypeError, ValueError, OverflowError):
        partner = 20
    base["partner"] = partner if 0 <= partner < len(PARTNERS) else 20

    # Pre-v4.1 favorites and Run Codes stored partner type in the level byte.
    level = str(raw.get("partner_level", "")).lower()
    numeric_level = len(level) == 1 and level in "123456789"
    if "partner_mode" not in raw:
        if level == "pro":
            base["partner_mode"] = "pro"
        elif numeric_level:
            base["partner_mode"] = "cpu"
    if base["partner_mode"] == "pro":
        base["partner_level"] = "pro"
    elif numeric_level:
        base["partner_level"] = int(level)
    return base


# V1 indexes are wire values. Keep these lists and TWISTS append-only.
_RUN_FIELDS = {
    "mode": ("allstar", "doubles", "adventure", "roguelike", "bossrush"),
    "length": LENGTHS, "difficulty": DIFFICULTIES, "stages": STAGE_POOLS,
    "rivals": RIVAL_STYLES, "items": ITEM_MODES, "lineup": LINEUP_MODES,
    "goals": GOAL_MODES, "finale": FINALE_MODES, "special": SPECIAL_MODES,
    "walk": (False, True), "roster": ("doubles", "grid"),
    "partner": range(len(PARTNERS)), "partner_level": ("pro", *range(1, 10)),
    "practice_fight": range(26),
}
_RUN_FIELDS_V2 = {**_RUN_FIELDS, "friendly_fire": (False, True), "launch": LAUNCH_MODES}
_RUN_FIELDS_V3 = {**_RUN_FIELDS_V2, "boss_mode": BOSS_MODES, "pro_speed": PRO_SPEEDS}
_RUN_VERSIONS = {
    "LHRUN.1.": _RUN_FIELDS,
    "LHRUN.2.": _RUN_FIELDS_V2,
    "LHRUN.3.": _RUN_FIELDS_V3,
    "LHRUN.4.": {**_RUN_FIELDS_V3, "solo_scaling": SOLO_SCALINGS},
}


def custom_ai(cfg):
    return cfg["boss_mode"] != "bosses" or cfg["pro_speed"] != "standard"


def random_seed() -> str:
    return str(secrets.randbits(32))


def true_solo(cfg: dict, play_kind: str) -> bool:
    return play_kind == "solo" and cfg["partner_mode"] == "none"


def encode_run_code(config: dict, *, resolve_seed: bool = True, play_kind: str = "solo") -> str:
    """Pack one byte per choice, twist mask, seed flag and uint32, then a typo checksum."""
    cfg = normalize_config(config)
    seed = cfg["seed"]
    if resolve_seed and seed == "random":
        seed = random_seed()
    prefix = "LHRUN.2." if modifier_token(cfg["friendly_fire"], cfg["launch"]) else "LHRUN.1."
    if custom_ai(cfg):
        prefix = "LHRUN.3."
    if true_solo(cfg, play_kind):
        prefix = "LHRUN.4."
    elif cfg["partner_mode"] == "none":
        # Co-op has no AI partner. Use the original dormant Pro byte.
        cfg["partner_level"] = "pro"
    data = bytes(values.index(cfg[key]) for key, values in _RUN_VERSIONS[prefix].items())
    data += bytes((sum(1 << TWISTS.index(t) for t in cfg["twists"]), seed == "random"))
    data += (0 if seed == "random" else int(seed)).to_bytes(4, "big")
    data += zlib.crc32(data).to_bytes(4, "big")
    return prefix + base64.urlsafe_b64encode(data).decode("ascii").rstrip("=")


def decode_run_code(code: str) -> dict:
    if not isinstance(code, str) or len(code) > 128:
        raise ValueError("Expected a short LHRUN Run Code.")
    code = code.strip()
    prefix, _, payload = code.rpartition(".")
    prefix += "."
    if prefix not in _RUN_VERSIONS:
        raise ValueError("Unknown Run Code. Paste a complete LHRUN.1 through LHRUN.4 code.")
    fields = _RUN_VERSIONS[prefix]
    try:
        raw = base64.b64decode(payload + "=" * (-len(payload) % 4), altchars=b"-_", validate=True)
        data = raw[:-4]
        if len(data) != len(fields) + 6 or zlib.crc32(data) != int.from_bytes(raw[-4:], "big"):
            raise ValueError
        cfg = {key: values[index] for (key, values), index in zip(fields.items(), data)}
    except (ValueError, IndexError) as exc:
        raise ValueError("Damaged Run Code. Copy the entire code and try again.") from exc
    # Older wire versions imply standard rules, even for a mode with different defaults.
    cfg = {**COMMON_RULES, **cfg}
    if "solo_scaling" in cfg:
        cfg["partner_mode"] = "none"
    cfg["twists"] = [t for i, t in enumerate(TWISTS) if data[-6] & (1 << i)]
    cfg["seed"] = "random" if data[-5] else str(int.from_bytes(data[-4:], "big"))
    # Normalization is forgiving for saved preferences. Reject any such repair on paste,
    # including unavailable twists, invalid flags and noncanonical base64 padding.
    normalized = normalize_config(cfg)
    if encode_run_code(normalized, resolve_seed=False) != code:
        raise ValueError("Invalid settings in Run Code.")
    return normalized


def boss_rush() -> dict:
    # Dynamic upgrades to Dynamic+ when both players have the Plus pack.
    return default_config("bossrush")


def launch_party() -> dict:
    return dict(default_config("allstar", length=7), friendly_fire=False, launch="party",
                stages="chaos", items="curated", special="frequent", lineup="themed")


def ironman_pro() -> dict:
    return dict(default_config("doubles", length=25, difficulty="hard"),
                rivals="pro", lineup="captains", finale="boss")


PRESETS = {"boss_rush": boss_rush, "launch_party": launch_party, "ironman_pro": ironman_pro}


def daily_challenge(today: date | None = None) -> dict:
    day = today or datetime.now(timezone.utc).date()
    rotation = (
        ("Chaos All-Star", dict(mode="allstar", stages="chaos", special="mixed")),
        ("Roguelike Combat Builds", dict(mode="roguelike", special="frequent")),
        ("Blitz + Hyper Sprint", dict(mode="allstar", length=7, special="frequent",
                                      lineup="shuffle", twists=["blitz", "hyper"])),
        ("Adventure Boss Duo", dict(mode="adventure", finale="boss")),
    )
    name, settings = rotation[day.toordinal() % len(rotation)]
    seed = int.from_bytes(hashlib.sha256(day.isoformat().encode("ascii")).digest()[:4], "big")
    cfg = normalize_config({**default_config(settings["mode"]), **settings, "seed": str(seed)})
    return {"title": f"Daily Challenge · {day.isoformat()} · {name}", "config": cfg}


def effective_ai_token(rivals: str, mutual_models: int) -> str:
    """Map user-facing Rivals choice + mutual model pack level (0/1/2) to canonical AI token."""
    if rivals == "original":
        return "vanilla"
    if rivals in ("competitive", "progressive"):
        return rivals
    if mutual_models <= 0:
        return "competitive"
    if rivals.endswith("_base"):
        return rivals.removesuffix("_base")
    return rivals + ("+" if mutual_models >= 2 else "")


def encounter_mask(cfg: dict, mutual_models: int) -> int:
    return sum(1 << TWISTS.index(t) for t in available_twists(cfg, mutual_models) if t in cfg["twists"])


def to_classic_spec(config: dict, *, mutual_models: int = 1, resolve_seed: bool = True,
                    play_kind: str = "couch") -> str:
    cfg = normalize_config(config)
    mode = MODES[cfg["mode"]]
    seed = cfg["seed"]
    if resolve_seed and seed == "random":
        seed = random_seed()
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
    mask = encounter_mask(cfg, mutual_models)
    modifier = modifier_token(cfg["friendly_fire"], cfg["launch"])
    if modifier or custom_ai(cfg) or (cfg["special"] != "off" and mask):
        token = cfg["special"] if mask else "off"
        if token != "off" and mask != 15:
            token += f":{mask:x}"
        parts.extend([mode["campaign"], token])
        if custom_ai(cfg):
            parts.extend([modifier or "std", cfg["boss_mode"], cfg["pro_speed"]])
        elif modifier:
            parts.append(modifier)
    elif mode["campaign"] != "classic":
        parts.append(mode["campaign"])
    spec = classic_settings("-".join(parts), generate=resolve_seed)
    return local_settings(spec, "none", cfg["solo_scaling"]) if true_solo(cfg, play_kind) else spec


def customized_fields(config: dict, *, play_kind: str = "couch") -> list[dict]:
    cfg = normalize_config(config)
    defaults = default_config(cfg["mode"])
    alone = true_solo(cfg, play_kind)
    diffs = []
    prefixes = {"friendly_fire": "Team Attack ", "boss_mode": "RL Bosses ", "pro_speed": "Pro Speed "}
    for key in ("stages", "rivals", "items", "lineup", "goals", "finale", "special",
                "friendly_fire", "launch", "boss_mode", "pro_speed"):
        if cfg[key] == defaults[key] or (alone and key == "friendly_fire" and cfg["solo_scaling"] == "1v1"):
            continue
        label = prefixes.get(key, "") + LABELS[key][cfg[key]]
        if alone and key in ("lineup", "finale"):
            label = cfg[key].title()
        if alone and key == "goals":
            if cfg[key] != "off" and defaults[key] != "off":
                continue
            label = "Goals off" if cfg[key] == "off" else "Solo goals"
        diffs.append({"key": key, "value": cfg[key], "label": label})
    available = available_twists(cfg)
    enabled = [t for t in available if t in cfg["twists"]]
    if cfg["special"] != "off" and enabled != available:
        diffs.append({"key": "twists", "value": enabled, "label": f"{len(enabled)} encounter types"})
    return diffs


def special_count(cfg: dict) -> int:
    """Upper bound when trained seats depend on the seed and fork."""
    if cfg["special"] == "off" or not cfg["twists"]:
        return 0
    length = cfg["length"]
    target = SPECIAL_TARGETS[cfg["special"]][LENGTHS.index(length)]
    if cfg["mode"] == "bossrush" and "enrage" not in cfg["twists"]:
        return 0
    if "enrage" in cfg["twists"]:
        return target
    campaign = MODES[cfg["mode"]]["campaign"]
    slots = last = 0
    for fight in range(2, length - 1):
        reserved = (fight % 8 in (4, 6)) if campaign == "adventure" else (campaign == "roguelike" and fight % 6 == 4)
        if (cfg["lineup"] == "captains" and fight % 3 == 0) or reserved:
            continue
        if cfg["special"] != "frequent" and fight == last + 1:
            continue
        slots += 1
        last = fight
    return min(target, slots)


def summarize(config: dict, *, mutual_models: int = 1, play_kind: str = "solo") -> dict:
    cfg = normalize_config(config)
    mode = MODES[cfg["mode"]]
    alone = true_solo(cfg, play_kind)
    duel = alone and cfg["solo_scaling"] == "1v1"
    diffs = customized_fields(cfg, play_kind=play_kind)
    hearts = HEARTS_BY_LENGTH[cfg["length"]]
    fog = FOG_BY_LENGTH[cfg["length"]]
    continues = CONTINUES_BY_DIFFICULTY[cfg["difficulty"]]
    levels = DIFFICULTY_LEVELS[cfg["difficulty"]]
    if cfg["mode"] == "bossrush":
        start = 6 + DIFFICULTIES.index(cfg["difficulty"])
        levels = f"Lv {start}–9" if start < 9 else "Lv 9"
    ai_token = effective_ai_token(cfg["rivals"], mutual_models)

    available = available_twists(cfg, mutual_models)
    cfg["twists"] = [t for t in cfg["twists"] if t in available]
    if ai_token in ("adaptive+", "pro+", "dynamic+"):
        ai_note = "7 neural-net PRO fighters (Fox, Falco, Marth, Yoshi, Luigi, Sheik, Captain Falcon) + 20XX"
    elif ai_token in ("adaptive", "pro", "dynamic"):
        ai_note = "4 neural-net PRO fighters (Fox, Falco, Marth, Yoshi) + 20XX"
    elif ai_token == "progressive":
        ai_note = "Original → 20XX competitive CPUs"
    elif ai_token == "vanilla":
        ai_note = "Original Melee CPUs"
    else:
        ai_note = "20XX competitive CPUs"
        if cfg["rivals"].removesuffix("_base") in TRAINED_RIVALS and mutual_models == 0:
            ai_note += " (Pro AI unavailable for this Run)"

    if ai_token.startswith("dynamic") and cfg["stages"] != "chaos":
        ai_note = "Original → 20XX · Selected fights draw from " + ai_note.removesuffix(" + 20XX")
    if cfg["stages"] == "chaos":
        ai_note = "Rivals use CPU control until Final Destination. Finale roster · " + ai_note
    if ai_token.removesuffix("+") in TRAINED_RIVALS:
        ai_note += f" · RL Bosses {LABELS['boss_mode'][cfg['boss_mode']]} · Pro Speed {LABELS['pro_speed'][cfg['pro_speed']]}"
    format_label = ""
    finale = LABELS["finale"][cfg["finale"]]
    if alone:
        format_label = "True Solo · " + ("Pure 1v1" if duel else "Classic Outnumbered")
        finale = cfg["finale"].title()
    elif play_kind == "solo":
        trained = cfg["partner_mode"] == "pro" and can_train_partner(cfg["partner"], mutual_models)
        format_label = "Solo + Pro" if trained else "Solo + CPU"
    supply = "Hearts" if alone else "shared Hearts"
    attack = "" if duel else f"Team Attack {LABELS['friendly_fire'][cfg['friendly_fire']]} · "
    bullets = [
        f"{hearts} {supply} · {continues} · Enemies {levels}",
        ai_note,
        f"{attack}Launch Ratio {LABELS['launch'][cfg['launch']]}",
        f"Items: {LABELS['items'][cfg['items']]} · Stages: {LABELS['stages'][cfg['stages']]} · Finale: {finale}",
    ]
    if alone:
        bullets.append(format_label if duel else format_label + " · 1v1 → 1v2 → 1v3")
        if cfg["goals"] != "off":
            bullets.append("Solo goals reward survival, speed and final eliminations.")
    if cfg["mode"] == "bossrush":
        cfg["twists"] = [t for t in cfg["twists"] if t == "enrage"]
    count = special_count(cfg)
    if count:
        labels = ", ".join(LABELS["twists"][t] for t in cfg["twists"])
        prefix = "Up to " if "enrage" in cfg["twists"] else ""
        bullets.append(f"{prefix}{count} surprise fight{'s' if count != 1 else ''} ({labels})")
        if prefix:
            change = "two" if cfg["pro_speed"] == "fast" else "four"
            bullets.append(f"Enrage needs a trained rival. Losing a stock removes {change} extra delay frames (actual timing depends on the active policy).")
    elif cfg["special"] != "off" and cfg["mode"] == "bossrush":
        bullets.append("Only Enrage can trigger in Boss Rush, and it needs a trained rival.")
    elif cfg["special"] != "off":
        bullets.append("Select an encounter type to enable surprise fights.")
    if alone and mode["campaign"] == "bossrush":
        bullets.append("Face Captains from fight one. RL Bosses can appear in supported matchups when enabled.")
    elif alone and cfg["lineup"] == "captains":
        bullets.append("Every third fight features a Captain.")
    elif alone and cfg["lineup"] == "themed":
        bullets.append("Every third fight features themed rivals.")
    elif mode["campaign"] == "bossrush":
        bullets.append("Face Captains from the start. A Boss Duo takes every third fight and the finale, with two stocks each.")
    elif cfg["lineup"] == "captains":
        bullets.append("Every third fight gives the first rival a second stock.")
    elif cfg["lineup"] == "themed":
        bullets.append("Every third fight brings a boosted themed duo.")
    if mode["campaign"] == "adventure":
        bullets.append("Before each even fight, choose a path and its reward.")
    elif mode["campaign"] == "roguelike":
        if alone:
            bullets.append("Build from 21 solo upgrades including 4 Cursed Relics. Unlock 9 synergies with goals on.")
        else:
            bullets.append("Spend shared coins or take free gifts. Combine 24 upgrades to unlock 9 synergies.")
        bullets.append("Cursed Altars offer powerful relics with a drawback for the rest of the Run.")

    headline = f"{mode['name']}{' ✎' if diffs else ''} · {cfg['length']} Fights · {LABELS['difficulty'][cfg['difficulty']]}"
    return {
        "mode": mode["id"],
        "modeName": mode["name"],
        "edited": bool(diffs),
        "editedChips": [d["label"] for d in diffs],
        "formatLabel": format_label,
        "headline": f"{format_label} · {headline}" if format_label else headline,
        "hearts": hearts,
        "fogAhead": fog,
        "specialCount": count,
        "continues": continues,
        "levels": levels,
        "career": mode["career"],
        "practice": mode["campaign"] == "classic",
        "aiToken": ai_token,
        "enrageAvailable": "enrage" in available,
        "bullets": bullets,
    }


def can_train_partner(fighter: int, models: int) -> bool:
    return (models >= 1 and fighter in (2, 9, 17, 20)) or (models >= 2 and fighter in (0, 7, 19))


def catalog_payload(models: int = 0) -> dict:
    return {
        "modes": [dict(mode, defaults={**COMMON_RULES, **mode["defaults"]}) for mode in MODES.values()],
        "partners": [{"id": i, "label": name, "pro": can_train_partner(i, models)}
                     for i, name in enumerate(PARTNERS)],
        "lengths": list(LENGTHS),
        "difficulties": [{"id": d, "label": LABELS["difficulty"][d], "levels": DIFFICULTY_LEVELS[d], "continues": CONTINUES_BY_DIFFICULTY[d]} for d in DIFFICULTIES],
        "options": {
            key: [{"id": k, "label": v} for k, v in mapping.items()]
            for key, mapping in LABELS.items()
            if key != "difficulty"
        },
    }
