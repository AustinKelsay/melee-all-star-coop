"""Local Classic career. Only confirmed, unassisted seat-zero results are eligible."""
import argparse
from collections import defaultdict
from contextlib import closing
from hashlib import sha256
from pathlib import Path
import re
import sqlite3
from typing import NamedTuple
from uuid import uuid4

from native.invite import LAUNCH_MODES, MODIFIER_TOKENS, campaign_name

ROOT = Path(__file__).resolve().parents[1] / ".local"
MODES = {"solo": "Solo + CPU", "local": "Local co-op", "native": "Rollback co-op"}
DIFFICULTIES = ("Easy", "Normal", "Hard", "Very Hard")
STAGES = ("Curated", "Competitive", "Home mix", "Classic Variety", "Classic Chaos")
AI = ("Competitive", "Vanilla", "Progressive", "Pro", "Adaptive", "Pro+", "Adaptive+", "Dynamic", "Dynamic+")
ITEMS = ("Off", "Classic", "Curated", "Scrambles Only")
SPECIAL = ("off", "occasional", "mixed", "frequent")
FINALES = ("Elite", "Encore", "Boss Duo")
GOALS = ("Classic", "Teamwork", "Off", "Doubles")
LINEUPS = ("Shuffle", "Themed", "Captains")
# Menu IDs match src/roster.hpp.
FIGHTERS = (
    "Captain Falcon", "Donkey Kong", "Fox", "Mr. Game & Watch", "Kirby", "Bowser", "Link", "Luigi",
    "Mario", "Marth", "Mewtwo", "Ness", "Peach", "Pikachu", "Ice Climbers", "Jigglypuff",
    "Samus", "Yoshi", "Zelda", "Sheik", "Falco", "Young Link", "Dr. Mario", "Roy", "Pichu", "Ganondorf",
)
TITLE = "THE LAST HEART   /   CLASSIC RECORDS"


class Fight(NamedTuple):
    game: int
    run: int
    seed: int
    fight: int
    length: int
    survivors: int
    bonus: int
    hearts: int
    victory: int
    sweep: int
    difficulty: int
    stages: int
    ai: int
    items: int
    lineup: int = 0
    goals: int = 0
    finale: int = 0
    pro_partner: int = 0
    special: int = 0
    twist_mask: int = 15
    # v8 victories append the locked menu IDs. Older records have no picks.
    p1: int = -1
    p2: int = -1
    modifiers: int = 0

    @property
    def rules(self):
        return (self.length, self.difficulty, self.stages, self.ai, self.items, self.lineup,
                self.goals, self.finale, self.modifiers, self.pro_partner, self.special, self.twist_mask)

    def follows(self, previous):
        if not (self.run and self.game and self.seed < 2**32 and self.length in (7, 13, 25)
                and 1 <= self.fight <= self.length and self.survivors <= 2
                and self.victory == int(self.fight == self.length and self.survivors > 0)
                and self.bonus <= int(self.survivors > 0 and not self.victory)
                and self.sweep <= int(self.survivors == 2 and self.victory)
                and self.difficulty < len(DIFFICULTIES) and self.stages < len(STAGES)
                and self.ai < len(AI) and self.items < len(ITEMS) and self.lineup < len(LINEUPS)
                and self.finale < len(FINALES) and self.pro_partner in (0, 1)
                and 0 <= self.modifiers < len(MODIFIER_TOKENS)
                and self.special < len(SPECIAL) and 1 <= self.twist_mask <= 127
                and ((self.p1 == self.p2 == -1) or
                     (self.victory and 0 <= self.p1 < 26 and 0 <= self.p2 < 26))
                and self.goals < len(GOALS) and not (self.goals == 2 and self.bonus)):
            return False
        if not previous:
            return self.fight == 1
        return (not previous.victory and self.fight == previous.fight + bool(previous.survivors)
                and self.game == previous.game + 1 and self.seed == previous.seed
                and self.rules == previous.rules)


def parse_record(line: bytes) -> Fight | None:
    """Decode one complete record without the line ending."""
    if re.fullmatch(rb"record: (?:v1(?: [0-9]{1,10}){14}|v2(?: [0-9]{1,10}){15}|v3(?: [0-9]{1,10}){16}|"
                    rb"v4(?: [0-9]{1,10}){17}|v5(?: [0-9]{1,10}){17} 1|"
                    rb"v6(?: [0-9]{1,10}){17} [01] [123] (?:[1-9]|1[0-5])|"
                    rb"v7(?: [0-9]{1,10}){17} [01] [123] (?:1[6-9]|[2-9][0-9]|1[01][0-9]|12[0-7])|"
                    rb"v8(?: [0-9]{1,10}){17} [01] [0-3] (?:[1-9]|[1-9][0-9]|1[01][0-9]|12[0-7])"
                    rb"(?: (?:[0-9]|1[0-9]|2[0-5])){2}|"
                    rb"v9(?: [0-9]{1,10}){17} [01] [0-3] (?:[1-9]|[1-9][0-9]|1[01][0-9]|12[0-7])"
                    rb"(?: -1 -1|(?: (?:[0-9]|1[0-9]|2[0-5])){2}) [1-5])", line):
        return Fight(*map(int, line.split()[2:]))
    return None


def read_events(output):
    # The process may be writing the final line. Ignore a torn record until
    # the newline arrives. ReportGame and KO lines are never career events.
    for line in output:
        if not line.endswith(b"\n"):
            output.seek(-len(line), 1)
            break
        if line.startswith(b"record: v") and (fight := parse_record(line[:-1].removesuffix(b"\r"))):
            yield fight


def career_log(room):
    # Windows separates stderr, with a single process in the online host folder.
    for log in (room / "0/campaign.log", room / "campaign.log"):
        if log.is_file():
            return log
    return room / "0/output"


def register(root, room, settings, mode):
    if (room.parent != root / "arena" or not room.name.startswith("play.") or
            mode not in MODES or campaign_name(settings) != "Classic"):
        raise ValueError("Expected a Classic play folder and mode")
    # A copied folder keeps its original identity. Never register existing
    # output from a rehearsal or virtual controller test as live play.
    marker = room / "career"
    if not marker.exists():
        if career_log(room).exists() or (room / "output").exists():
            raise ValueError("Register before launching Classic")
        with marker.open("x", newline="\n") as target:
            target.write(f"{uuid4().hex} {mode}\n")


def collect(db, root):
    # Session names are random. Import unseen sessions in registration order.
    markers = (root / "arena").glob("play.*/career")
    for marker in sorted(markers, key=lambda path: (path.stat().st_mtime_ns, path)):
        match = re.fullmatch(rb"([0-9a-f]{32}) (solo|native|local)\n", marker.read_bytes())
        if not match:
            continue
        session, mode = (value.decode() for value in match.groups())
        log = career_log(marker.parent)
        if not log.is_file():
            continue
        cursor = db.execute("SELECT position FROM offsets WHERE session = ?", (session,)).fetchone()
        start = cursor[0] if cursor else 0
        if log.stat().st_size <= start:
            continue
        with log.open("rb") as output:
            output.seek(start)
            save(db, session, mode, read_events(output))
            # Commit the cursor and results together. Copied or concurrently
            # opened sessions can never roll the cursor backwards.
            db.execute("INSERT INTO offsets VALUES (?, ?) ON CONFLICT(session) DO UPDATE "
                       "SET position = max(position, excluded.position)", (session, output.tell()))


def import_solo(db, room):
    """Recover the first completed Run from the pre-records Solo build."""
    logs = [(room / seat / "output").read_text(errors="replace") for seat in ("0", "1")]
    if (not re.search(r"^solo: P1 GC port [1-4], CPU level ", logs[0], re.M)
            or (room / "career").exists() or any("record: v" in log or "journey:" in log for log in logs)):
        raise ValueError("Choose a pre-records Solo session with a physical controller")

    def evidence(log):
        before, victory, _ = log.partition("\ncoop: victory\n")
        if not victory or "coop: interrupted" in before or "coop: synthetic" in before:
            raise ValueError("Missing a completed first Run")
        return "\n".join(line for line in before.splitlines()
                         if line.startswith(("classic: seed ", "coop: game ", "challenge: game ", "score: game ")))

    report = evidence(logs[0])
    if report != evidence(logs[1]):
        raise ValueError("The two clients disagree about this Run")
    fights = []
    together = "play: Clean Sweep enabled" in logs[0].split("\ncoop: victory\n")[0]
    for block in report.split("classic: seed ")[1:]:
        header = re.match(r"(\d+) game (\d+) fight (\d+)/(\d+) stage \d+ pair \d+ \d+ level (\d+) hearts (\d+)\n", block)
        if not header:
            raise ValueError("Invalid legacy fight")
        seed, game, number, length, level, hearts = map(int, header.groups())
        if not fights:
            # The old build always opened at CPU level 1, 3, 5 or 7.
            difficulty = (1, 3, 5, 7).index(level)
        stocks = re.findall(rf"^coop: game {game} port ([01]) stocks ([01]) ", block, re.M)
        if [port for port, _ in stocks] != ["0", "1"] or f"\nscore: game {game} cpu outs " not in block:
            raise ValueError("Missing final stocks or score")
        survivors = sum(int(stock) for _, stock in stocks)
        together = together and survivors == 2
        bonus = int(bool(re.search(rf"^challenge: game {game} .+ earned hearts ", block, re.M)))
        victory = int(number == length and survivors > 0)
        f = Fight(game, 1, seed, number, length, survivors, bonus, hearts + bonus, victory,
                  int(victory and together), difficulty, 0, 0, 0)
        if not f.follows(fights and fights[-1]) or game != len(fights) + 1:
            raise ValueError("Incomplete legacy Run")
        fights.append(f)
    if not fights or not fights[-1].victory:
        raise ValueError("Missing the finale")
    save(db, sha256(report.encode()).hexdigest(), "solo", fights)


def save(db, session, mode, fights):
    def fields(f):
        # The SQLite fields column is a variable-length numeric payload.
        # Only modified Runs need v9. Keep legacy widths byte-for-byte.
        width = 22 if f.p1 >= 0 else 20 if f.special else 18 if f.pro_partner else 17
        return " ".join(map(str, f if f.modifiers else f[:width]))

    db.executemany("INSERT OR IGNORE INTO events VALUES (?, ?, ?, ?)",
                   ((session, f.game, mode, fields(f)) for f in fights))


def count(n, word):
    return f"{n} {word}" + ("s" if n != 1 else "")


def rank(run):
    wins = sum(bool(f.survivors) for f in run)
    return wins, -len(run), sum(f.survivors == 2 for f in run), run[-1].hearts


def _replay_rules(f):
    """Use the confirmed rules, which may differ from the launch settings."""
    # Most labels are already the corresponding launch option in title case.
    aliases = {"Very Hard": "veryhard", "Home mix": "home", "Classic Variety": "variety",
               "Classic Chaos": "chaos", "Boss Duo": "boss", "Scrambles Only": "scrambles"}
    options = {
        "LENGTH": str(f.length), "DIFFICULTY": DIFFICULTIES[f.difficulty], "SEED": str(f.seed),
        "STAGES": STAGES[f.stages], "AI": AI[f.ai], "ITEMS": ITEMS[f.items],
        "LINEUP": LINEUPS[f.lineup], "GOALS": GOALS[f.goals], "FINALE": FINALES[f.finale],
    }
    return {key: aliases.get(value, value.lower()) for key, value in options.items()}


def replay_command(mode, f):
    target = {"solo": "solo", "local": "classic", "native": "native-classic"}[mode]
    options = _replay_rules(f)
    if f.special:
        options["SPECIAL"] = SPECIAL[f.special] + (f":{f.twist_mask:x}" if f.twist_mask != 15 else "")
    if f.modifiers:
        options["MODIFIERS"] = MODIFIER_TOKENS[f.modifiers]
    if f.pro_partner:
        options["PARTNER"] = "pro"
    args = " ".join(f"{name}={value}" for name, value in options.items())
    return f"make {target} {args}"


class Career(NamedTuple):
    runs: dict
    wins: int
    clears: int
    bonuses: int
    milestones: list
    endings: set
    fighters: int


def _career(rows):
    runs = defaultdict(list)
    recency = {}
    for session, mode, fields, rowid in rows:
        f = Fight(*map(int, fields.split()))
        current = runs.get((session, mode, f.run))
        if (not f.pro_partner or mode == "solo") and f.follows(current and current[-1]):
            runs[session, mode, f.run].append(f)
            recency[session, mode, f.run] = rowid
    # Validate in game order, then order by the last accepted event. SQLite
    # preserves insertion order even after the original play folders are gone.
    runs = {key: runs[key] for key in sorted(runs, key=recency.get)}
    games = [f for run in runs.values() for f in run]
    wins = sum(bool(f.survivors) for f in games)
    clears = sum(f.victory for f in games)
    bonuses = sum(f.bonus for f in games)
    milestones = [
        ("Teamwork", "Earn a bonus Heart", bonuses),
        ("First clear", "Finish a Classic Run", clears),
        ("Comeback", "Win a Run after using a continue",
         any(run[-1].victory and len(run) > run[-1].length for run in runs.values())),
        ("Last Heart", "Clear the finale with no Hearts left", any(f.victory and not f.hearts for f in games)),
        ("Clean Sweep", "Opt in and both survive every fight", any(f.sweep for f in games)),
        ("Double Act", "Earn two Doubles Hearts in one Run",
         any(GOALS[run[0].goals]=="Doubles" and sum(f.bonus for f in run)>=2 for run in runs.values())),
    ]
    endings = {f.finale for f in games if f.victory}
    fighters = 0
    for (_, mode, _), run in runs.items():
        last = run[-1]
        if last.victory and last.p1 >= 0:
            fighters |= 1 << last.p1
            if mode != "solo":  # A CPU or Pro partner never earns a clear.
                fighters |= 1 << last.p2
    return Career(runs, wins, clears, bonuses, milestones, endings, fighters)


def _load_career(root, legacy=None):
    folder = root / "records"
    database = folder / "classic.sqlite"
    # A new install can display the wall before it has any writable game data.
    if not legacy and not database.exists() and not any((root / "arena").glob("play.*/career")):
        return _career(())
    folder.mkdir(mode=0o700, parents=True, exist_ok=True)
    with closing(sqlite3.connect(database)) as db, db:
        db.execute("CREATE TABLE IF NOT EXISTS events (session TEXT, game INTEGER, mode TEXT,"
                   " fields TEXT, PRIMARY KEY (session, game))")
        db.execute("CREATE TABLE IF NOT EXISTS offsets (session TEXT PRIMARY KEY, position INTEGER)")
        if legacy:
            import_solo(db, legacy)
        collect(db, root)
        return _career(db.execute("SELECT session, mode, fields, rowid FROM events ORDER BY session, game"))


def _personal_bests(runs):
    best = {}
    for (_, mode, _), run in runs.items():
        f = run[-1]
        key = mode, *f.rules
        if key not in best or rank(run) > rank(best[key]):
            best[key] = run
    for key, run in sorted(best.items()):
        f = run[-1]
        won = rank(run)[0]
        team = "Solo + Pro partner" if f.pro_partner else MODES[key[0]]
        line = (f"{team}   /   {DIFFICULTIES[f.difficulty]}   /   {won}/{f.length}   /   "
                f"{count(len(run), 'attempt')}   /   seed {f.seed}")
        yield key[0], f, line


def _recent_run(mode, run):
    # Keep the standalone records CLI and native build kit independent of the GUI.
    from launcher.modes import TRAINED_RIVALS, TWISTS, normalize_config

    f = run[-1]
    cfg = {key.lower(): value for key, value in _replay_rules(f).items()}
    ai = cfg.pop("ai")
    rivals = ai + "_base" if ai in TRAINED_RIVALS else ai.removesuffix("+")
    # Match Setup::identify when the Classic record has no launcher tab.
    doubles = cfg["stages"] == "competitive" and cfg["goals"] == "doubles"
    cfg.update(mode="doubles" if doubles else "allstar",
               rivals="original" if ai == "vanilla" else rivals, special=SPECIAL[f.special],
               twists=[name for i, name in enumerate(TWISTS) if f.twist_mask & (1 << i)],
               friendly_fire=not (f.modifiers & 1), launch=LAUNCH_MODES[f.modifiers // 2])
    if mode == "solo":
        cfg["partner_level"] = "pro" if f.pro_partner else 7
        if f.p2 >= 0:
            cfg["partner"] = f.p2
    return dict(mode=mode, modeLabel="Solo + Pro partner" if f.pro_partner else MODES[mode],
                difficulty=DIFFICULTIES[f.difficulty], length=f.length, wins=rank(run)[0],
                victory=bool(f.victory), seed=f.seed, fighters=[FIGHTERS[i] for i in (f.p1, f.p2) if i >= 0],
                config=normalize_config(cfg))


def _sky(root, career):
    medals = {name for name, _, earned in career.milestones if earned}
    skies = (
        ("Starlight", "Always available", True),
        ("Aurora", "Earn Teamwork", "Teamwork" in medals),
        ("Sunrise", "Earn First Clear", "First clear" in medals),
        ("Eclipse", "Clear the Boss Duo finale", 2 in career.endings),
        ("Golden Zenith", "Earn Clean Sweep or clear with 5 fighters",
         "Clean Sweep" in medals or career.fighters.bit_count() >= 5),
        ("Meteor Shower", "Clear all three finales", all(i in career.endings for i in range(3))),
    )
    options = [dict(id=i, name=name, unlockHint=hint, unlocked=unlocked)
               for i, (name, hint, unlocked) in enumerate(skies)]
    try:
        saved = (root / "records/sky").read_bytes().strip()
    except OSError:
        saved = b""
    current = next((o["id"] for o in options if o["unlocked"] and saved == str(o["id"]).encode()), 0)
    return dict(current=current, options=options)


def set_sky(root, sky_id: int) -> dict:
    sky = _sky(root, _load_career(root))
    if type(sky_id) is not int or not 0 <= sky_id < len(sky["options"]):
        raise ValueError("Choose a Sanctuary sky.")
    option = sky["options"][sky_id]
    if not option["unlocked"]:
        raise ValueError(f"{option['name']} is locked. {option['unlockHint']}.")
    path = root / "records/sky"
    path.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
    temp = path.with_suffix(f".{uuid4().hex}.tmp")
    try:
        temp.write_bytes(str(sky_id).encode())
        temp.replace(path)
    finally:
        temp.unlink(missing_ok=True)
    return dict(sky, current=sky_id)


def career_summary(root):
    """Collect newly confirmed fights and expose the same local credit as the lobby."""
    career = _load_career(root)
    return {
        "sky": _sky(root, career),
        "recentRuns": [_recent_run(key[1], career.runs[key]) for key in reversed(list(career.runs)[-10:])],
        "medals": [dict(name=name, description=goal, earned=bool(earned))
                   for name, goal, earned in career.milestones],
        "finales": [dict(id=key, name=name, cleared=i in career.endings)
                    for i, (key, name) in enumerate(zip(("elite", "encore", "boss"), FINALES))],
        "clearWall": {
            "clearedCount": career.fighters.bit_count(), "total": len(FIGHTERS), "mask": career.fighters,
            "fighters": [dict(id=i, name=name, cleared=bool(career.fighters & (1 << i)))
                         for i, name in enumerate(FIGHTERS)],
        },
        "totals": {
            "runs": len(career.runs), "clears": career.clears,
            "fights": sum(map(len, career.runs.values())),
            "bestProgress": max((rank(run)[0] for run in career.runs.values()), default=0),
        },
        "personalBests": [f"{line} · {AI[f.ai]} · {FINALES[f.finale]}"
                          for _, f, line in _personal_bests(career.runs)],
    }


def main_view(root, registration=None, legacy=None, *, lobby=False):
    if registration:
        register(root, *registration)
    runs, wins, clears, bonuses, milestones, endings, fighters = _load_career(root, legacy)
    brief = bool(registration)
    if not runs:
        if lobby:
            return "0|0|"
        if brief:
            return ""
        return TITLE + "\n\nFinish a Classic fight to start your record."
    summary = "   /   ".join((count(wins, "win"), count(clears, "clear"), count(bonuses, "bonus Heart")))
    if lobby:
        mask = sum(1 << i for i, (_, _, earned) in enumerate(milestones) if earned)
        # Keep the original medal bits stable. An old record with no
        # finale field is an Elite Run.
        mask |= sum(1 << (6+i) for i in endings)
        return f"{mask}|{fighters}|{summary}"
    if brief:
        return summary
    together = sum(f.survivors == 2 for run in runs.values() for f in run)
    names = ", ".join(FINALES[i] for i in sorted(endings))
    output = [TITLE, "", summary,
              f"Finales cleared   {len(endings)}/{len(FINALES)}"+("   /   "+names if names else ""),
              f"Fighters cleared   {fighters.bit_count()}/{len(FIGHTERS)}",
              f"{count(len(runs), 'Run')}   /   {count(sum(map(len, runs.values())), 'attempt')}   /   {count(together, 'win')} together",
              "", "PERSONAL BESTS"]
    for mode, f, line in _personal_bests(runs):
        items = f"{ITEMS[f.items]} items" if f.items else "Items off"
        output.extend([
            f"  {line}",
            f"    {STAGES[f.stages]} stages, {AI[f.ai]} AI, {items}, {LINEUPS[f.lineup]} lineup, {GOALS[f.goals]} goals, {FINALES[f.finale]} finale",
            f"    {replay_command(mode, f)}",
        ])
    output.extend(["", "MILESTONES"])
    output.extend(f"  [{'x' if earned else ' '}] {name:<14} {goal}" for name, goal, earned in milestones)
    return "\n".join(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    action = parser.add_mutually_exclusive_group()
    action.add_argument("--import-solo", type=Path, metavar="FOLDER")
    action.add_argument("--register", nargs=3, metavar=("FOLDER", "SETTINGS", "MODE"))
    parser.add_argument("--lobby", action="store_true", help="Print medals|fighter clears|summary")
    args = parser.parse_args()
    if args.register:
        args.register[0] = Path(args.register[0]).resolve()
    try:
        print(main_view(ROOT, args.register, args.import_solo, lobby=args.lobby))
    except (OSError, sqlite3.Error, ValueError) as exc:
        parser.exit(1, f"Classic records unavailable. {exc}\n")
