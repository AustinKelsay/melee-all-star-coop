"""Local campaign career from confirmed fights on this computer."""
import argparse
from collections import defaultdict
from contextlib import closing
from hashlib import sha256
from itertools import islice
from pathlib import Path
import re
import sqlite3
from typing import NamedTuple
from uuid import uuid4

from native.invite import BOSS_MODES, PRO_SPEEDS, LAUNCH_MODES, MODIFIER_TOKENS, campaign_name

ROOT = Path(__file__).resolve().parents[1] / ".local"
MODES = {"solo": "Solo + CPU", "local": "Local co-op", "native": "Rollback co-op", "guest": "Rollback guest"}
CAMPAIGNS = ("classic", "adventure", "roguelike", "bossrush")
# Bits 6–8 are reserved for the three finales, including in archived lobbies.
MEDAL_BITS = (0, 1, 2, 3, 4, 5, 9, 10, 11)
# src/market.hpp Good order, excluding supplies and one-fight tonics.
UPGRADES = ("Herbal Tea", "Coin Pouch", "Second Wind", "Shared Heart", "Team Spirit", "Heart Seed",
            "Coin Charm", "Rescue Bell", "Power Badge", "Glass Cannon", "Titan Armor", "Clutch Fang",
            "Vampire Fang", "Bounty Hunter", "Twin Shield", "Merchant's Crest",
            "Momentum Band", "Iron Anchor", "Scavenger Pack", "Phoenix Feather",
            "Blood Oath", "Fragile Crown", "Greed Pact", "Soul Tax")
CURSED_UPGRADES = UPGRADES[20:]
CURSED_MASK = sum(1 << bit for bit in range(20, len(UPGRADES)))
CAMPAIGN_LABELS = ("Classic", "Adventure", "Roguelike", "Boss Rush")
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
TITLE = "THE LAST HEART   /   CAREER RECORDS"


class Fight(NamedTuple):
    game: int
    run: int
    seed: int
    fight: int
    length: int
    survivors: int
    goal_earned: int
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
    campaign: int = 0
    guest: int = 0
    upgrades: int = 0
    boss_mode: int = 0
    pro_speed: int = 0
    # None distinguishes legacy payloads from v12 attempts without a score.
    stats_ok: int | None = None
    p1_kos: int = 0
    p1_dealt: int = 0
    p1_taken: int = 0
    p1_deaths: int = 0
    p2_kos: int = 0
    p2_dealt: int = 0
    p2_taken: int = 0
    p2_deaths: int = 0
    p1_pick: int = -1
    p2_pick: int = -1
    solo_format: int = 0

    @property
    def bonus_heart(self):
        # v10 stores the goal result. At each eighth Adventure fight only
        # Summit offers a goal (Refuge has none), and it pays recovery.
        return self.goal_earned and not (self.campaign == 1 and self.fight % 8 == 0)

    @property
    def rules(self):
        return (self.length, self.difficulty, self.stages, self.ai, self.items, self.lineup,
                self.goals, self.finale, self.modifiers, self.boss_mode, self.pro_speed, self.solo_format,
                self.pro_partner, self.special, self.twist_mask)

    def follows(self, previous):
        if not (self.run and self.game and self.seed < 2**32 and self.length in (7, 13, 25)
                and 1 <= self.fight <= self.length and self.survivors <= (1 if self.solo_format else 2)
                and self.victory == int(self.fight == self.length and self.survivors > 0)
                and self.goal_earned <= int(self.survivors > 0 and not self.victory)
                and self.sweep <= int(self.survivors == (1 if self.solo_format else 2) and self.victory)
                and self.difficulty < len(DIFFICULTIES) and self.stages < len(STAGES)
                and self.ai < len(AI) and self.items < len(ITEMS) and self.lineup < len(LINEUPS)
                and self.finale < len(FINALES) and self.pro_partner in (0, 1)
                and 0 <= self.modifiers < len(MODIFIER_TOKENS)
                and 0 <= self.boss_mode < len(BOSS_MODES) and 0 <= self.pro_speed < len(PRO_SPEEDS)
                and self.special < len(SPECIAL) and 1 <= self.twist_mask <= 127
                and ((self.p1 == self.p2 == -1) or
                     (self.victory and 0 <= self.p1 < 26 and (self.p2 == -1 if self.solo_format else 0 <= self.p2 < 26)))
                and self.goals < len(GOALS) and not (self.goals == 2 and self.goal_earned)):
            return False
        if not previous:
            return self.fight == 1
        return (not previous.victory and self.fight == previous.fight + bool(previous.survivors)
                and self.game == previous.game + 1 and self.seed == previous.seed
                and self.guest == previous.guest and self.campaign == previous.campaign
                and self.rules == previous.rules)


def parse_record(line: bytes) -> Fight | None:
    """Decode one complete record without the line ending."""
    if line.startswith(b"record: v13 "):
        base, _, fmt = line.rpartition(b" ")
        if fmt == b"0":
            return parse_record(base.replace(b"record: v13 ", b"record: v12 ", 1))
        if fmt not in (b"1", b"2") or not re.fullmatch(
                rb"record: v13(?: [0-9]{1,10}){17} 0 [0-3] [1-9][0-9]{0,2}"
                rb" (?:-1|[0-9]|1[0-9]|2[0-5]) -1 [0-5] [0-3] 0 [0-9]{1,8}"
                rb" [0-2] [0-2] [01](?: [0-9]{1,10}){3} [01] 0 0 0 0 (?:[0-9]|1[0-9]|2[0-5]) -1", base):
            return None
        f = Fight(*map(int, line.split()[2:]))
        if (f.twist_mask > 127 or f.victory != int(f.p1 >= 0) or f.upgrades >= 1 << 24
                or (f.upgrades and f.campaign != 2) or f.p1_deaths + f.survivors != 1
                or (f.victory and f.p1 != f.p1_pick)):
            return None
        return f
    if line.startswith(b"record: v12 "):
        if not re.fullmatch(rb"record: v12(?: [0-9]{1,10}){17} [01] [0-3] [1-9][0-9]{0,2}"
                            rb"(?: -1 -1|(?: (?:[0-9]|1[0-9]|2[0-5])){2}) [0-5] [0-3] [01] [0-9]{1,8}"
                            rb" [0-2] [0-2] [01](?:(?: [0-9]{1,10}){3} [01]){2}"
                            rb"(?: (?:-1|[0-9]|1[0-9]|2[0-5])){2}", line):
            return None
        f = Fight(*map(int, line.split()[2:]))
        if (f.twist_mask > 127 or f.victory != int(f.p1 >= 0) or f.upgrades >= 1 << 24
                or (f.upgrades and f.campaign != 2)
                or (f.stats_ok and f.p1_deaths + f.p2_deaths + f.survivors != 2)):
            return None
        return f
    # v11 appends two non-redundant AI settings to the intact v10 payload.
    if line.startswith(b"record: v11 "):
        prefix, mode, speed = line.rsplit(b" ", 2)
        if mode not in (b"0", b"1", b"2") or speed not in (b"0", b"1", b"2") or mode == speed == b"0":
            return None
        base = parse_record(prefix.replace(b"record: v11 ", b"record: v10 ", 1))
        return base and base._replace(boss_mode=int(mode), pro_speed=int(speed))
    # v10 always writes the full v9 prefix (including zero modifiers).
    if line.startswith(b"record: v10 "):
        if not re.fullmatch(rb"record: v10(?: [0-9]{1,10}){17} [01] [0-3] [1-9][0-9]{0,2}"
                            rb"(?: -1 -1|(?: (?:[0-9]|1[0-9]|2[0-5])){2}) [0-5] [012] [01] [0-9]{1,5}", line):
            return None
        f = Fight(*map(int, line.split()[2:]))
        if (f.twist_mask > 127 or f.victory != int(f.p1 >= 0) or f.upgrades >= 1 << 16
                or (f.upgrades and not (f.campaign == 2 and f.victory))):
            return None
        return f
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


def career_log(room, mode="local"):
    # Windows splits stderr and runs one online process at the room root.
    seat = room / ("1" if mode == "guest" else "0")
    for log in (seat / "campaign.log", room / "campaign.log"):
        if log.is_file():
            return log
    return seat / "output"


def register(root, room, settings, mode):
    if (room.parent not in (root / "arena", root / "records/arena") or not room.name.startswith("play.") or
            mode not in MODES or campaign_name(settings).lower() not in CAMPAIGNS):
        raise ValueError("Expected a campaign play folder and mode")
    # A copied folder keeps its original identity. Never register existing
    # output from a rehearsal or virtual controller test as live play.
    marker = room / "career"
    if not marker.exists():
        if any((folder / name).exists() for folder in (room, room / "0", room / "1")
               for name in ("output", "campaign.log")):
            raise ValueError("Register before launching a campaign")
        with marker.open("x", newline="\n") as target:
            target.write(f"{uuid4().hex} {mode}\n")


def _markers(root):
    for folder in (root/"arena", root/"records/arena"):
        yield from folder.glob("play.*/career")


def collect(db, root):
    # Session names are random. Import unseen sessions in registration order.
    markers = _markers(root)
    for marker in sorted(markers, key=lambda path: (path.stat().st_mtime_ns, path)):
        match = re.fullmatch(rb"([0-9a-f]{32}) (solo|native|local|guest)\n", marker.read_bytes())
        if not match:
            continue
        session, mode = (value.decode() for value in match.groups())
        log = career_log(marker.parent, mode)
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
        # Classic host events with no new information retain the compact legacy widths.
        if f.stats_ok is not None:
            return " ".join(map(str, f))
        if f.boss_mode or f.pro_speed:
            return " ".join(map(str, f[:28]))
        if f.campaign or f.guest:
            return " ".join(map(str, f[:26]))
        width = 22 if f.p1 >= 0 else 20 if f.special else 18 if f.pro_partner else 17
        return " ".join(map(str, f[:23] if f.modifiers else f[:width]))

    db.executemany("INSERT OR IGNORE INTO events VALUES (?, ?, ?, ?)",
                   ((session, f.game, mode, fields(f)) for f in fights if f.guest == (mode == "guest")))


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
    target = {"solo": "solo", "local": "classic", "native": "native-classic", "guest": "native-classic"}[mode]
    options = _replay_rules(f)
    if f.campaign:
        options["MODE"] = CAMPAIGNS[f.campaign]
    if f.special:
        options["SPECIAL"] = SPECIAL[f.special] + (f":{f.twist_mask:x}" if f.twist_mask != 15 else "")
    if f.modifiers:
        options["MODIFIERS"] = MODIFIER_TOKENS[f.modifiers]
    if f.boss_mode or f.pro_speed:
        options["MODIFIERS"] = "-".join((MODIFIER_TOKENS[f.modifiers] or "std",
                                          BOSS_MODES[f.boss_mode], PRO_SPEEDS[f.pro_speed]))
    elif f.campaign == 3 and not f.modifiers:
        options["MODIFIERS"] = ""
    if mode == "solo":
        options["PARTNER"] = "none" if f.solo_format else "pro" if f.pro_partner else "cpu"
        if f.solo_format:
            options["SOLO_SCALING"] = ("", "1v1", "outnumbered")[f.solo_format]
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
        if (f.guest == (mode == "guest") and (not (f.pro_partner or f.solo_format) or mode == "solo")
                and f.follows(current and current[-1])):
            runs[session, mode, f.run].append(f)
            recency[session, mode, f.run] = rowid
    # Validate in game order, then order by the last accepted event. SQLite
    # preserves insertion order even after the original play folders are gone.
    runs = {key: runs[key] for key in sorted(runs, key=recency.get)}
    games = [f for run in runs.values() for f in run]
    wins = sum(bool(f.survivors) for f in games)
    clears = sum(f.victory for f in games)
    bonuses = sum(f.bonus_heart for f in games)
    milestones = [
        ("Teamwork", "Meet a fight goal", any(f.goal_earned for f in games)),
        ("First clear", "Win the finale", clears),
        ("Comeback", "Win a Run after using a continue",
         any(run[-1].victory and len(run) > run[-1].length for run in runs.values())),
        ("Last Heart", "Clear the finale with no Hearts left", any(f.victory and not f.hearts for f in games)),
        ("Clean Sweep", "Opt in and both survive every fight", any(f.sweep for f in games)),
        ("Double Act", "Meet two Doubles goals in one Run",
         any(not run[0].solo_format and GOALS[run[0].goals]=="Doubles" and sum(f.goal_earned for f in run)>=2 for run in runs.values())),
        ("Trailblazer", "Clear an Adventure Run", any(f.victory and f.campaign == 1 for f in games)),
        ("Buildcraft", "Clear a Roguelike Run", any(f.victory and f.campaign == 2 for f in games)),
        ("Boss Slayer", "Win a Run in Boss Rush.", any(f.victory and f.campaign == 3 for f in games)),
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
    if not legacy and not database.exists() and not any(_markers(root)):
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


def _team_label(mode, f):
    if f.solo_format:
        return "Solo (1v1)" if f.solo_format == 1 else "Solo (Outnumbered)"
    return "Solo + Pro" if f.pro_partner else MODES[mode]


def _finale_label(f):
    return "Boss" if f.solo_format and f.finale == 2 else FINALES[f.finale]


def _personal_bests(runs):
    best = {}
    for (_, mode, _), run in runs.items():
        f = run[-1]
        key = mode, f.campaign, *f.rules
        if key not in best or rank(run) > rank(best[key]):
            best[key] = run
    for key, run in sorted(best.items()):
        f = run[-1]
        won = rank(run)[0]
        team = _team_label(key[0], f)
        if f.campaign:
            team = CAMPAIGN_LABELS[f.campaign] + " · " + team
        line = (f"{team}   /   {DIFFICULTIES[f.difficulty]}   /   {won}/{f.length}   /   "
                f"{count(len(run), 'attempt')}   /   seed {f.seed}")
        yield key[0], f, line


def _picks(run):
    # Picks survive a loss. Only the separate victory IDs grant clear credit.
    p1 = next((f.p1_pick for f in reversed(run) if f.p1_pick >= 0), run[-1].p1)
    p2 = next((f.p2_pick for f in reversed(run) if f.p2_pick >= 0), run[-1].p2)
    return p1, p2


def _team_stats(run, picks):
    attempts = [f for f in run if f.stats_ok == 1]
    stats = {}
    for seat, pick in zip(("p1", "p2"), picks):
        player = {key: sum(getattr(f, seat + "_" + key) for f in attempts)
                  for key in ("kos", "dealt", "taken", "deaths")}
        player.update(fighter=FIGHTERS[pick] if pick >= 0 else "", fightsRecorded=len(attempts),
                      saved=len(attempts) - player["deaths"])
        if seat == "p2" and run[-1].solo_format:
            player.update(saved=0, fightsRecorded=0)
        stats[seat] = player
    totals = {key: stats["p1"][key] + stats["p2"][key] for key in ("kos", "dealt", "taken", "deaths", "saved")}
    stats["totals"] = dict(totals, fightsRecorded=len(attempts))
    return stats


def _highlights(run, stats):
    f = run[-1]
    a, b = stats["p1"], stats["p2"]
    # Like ResultPrompt, don't declare a leader from incomplete scores.
    if a["fightsRecorded"] == len(run) and (f.victory or f.fight > 1):
        if f.solo_format:
            if a["kos"] and a["kos"] >= rank(run)[0]:
                yield "Finisher"
            if a["dealt"] >= 100:
                yield "Damage Engine"
        elif a["kos"] != b["kos"]:
            yield "P1 KO Leader" if a["kos"] > b["kos"] else "P2 KO Leader"
        elif a["kos"]:
            yield "Co-MVPs"
        if not f.solo_format and a["dealt"] != b["dealt"] and max(a["dealt"], b["dealt"]) >= 100:
            yield "P1 Damage Engine" if a["dealt"] > b["dealt"] else "P2 Damage Engine"
        if not f.solo_format and f.sweep:
            yield "Untouchable"
        elif not f.solo_format and abs(a["taken"] - b["taken"]) >= 50:
            yield "P1 Untouchable" if a["taken"] < b["taken"] else "P2 Untouchable"
        if f.victory and (f.hearts <= 1 or len(run) > f.length):
            yield "Clutch Survivor"
        if f.victory and f.hearts >= 3:
            yield "Heart Saver"
    if f.sweep:
        yield "Clean Sweep"
    if f.victory and f.campaign == 2 and f.upgrades & CURSED_MASK:
        yield "Cursed Clear"


def _card_text(card):
    lines = [f"The Last Heart · {card['modeName']} · {card['team']} · {card['difficulty']}",
             f"{card['outcome']} · {card['wins']}/{card['length']} fights won"]
    stats = card["teamStats"]
    recorded = stats["totals"]["fightsRecorded"]
    if recorded and recorded < card["attempts"]:
        lines.append(f"Stats from {recorded}/{card['attempts']} attempts")
    for seat in (("p1",) if card.get("soloFormat") else ("p1", "p2")):
        player = stats[seat]
        line = f"{seat.upper()} {player['fighter'] or 'Unknown'}"
        if recorded:
            line += (f" · {count(player['kos'], 'KO')} · {player['dealt']}% dealt · {player['taken']}% taken"
                     f" · {count(player['deaths'], 'death')} · {player['saved']} saved")
        if player["fightsRecorded"] or player["fighter"]:
            lines.append(line)
    if card["highlights"]:
        lines.append(" · ".join(card["highlights"]))
    build = card["build"]
    if build:
        standard = [name for name in build["upgrades"] if name not in build["cursed"]]
        if standard or not build["cursed"]:
            lines.append("Build · " + (", ".join(standard) or "No upgrades"))
        if build["cursed"]:
            lines.append("Cursed · " + ", ".join(build["cursed"]))
        if build["synergies"]:
            lines.append("Synergies · " + ", ".join(build["synergies"]))
    lines.append(f"Seed {card['seed']}" + (f" · Run Code {card['runCode']}" if card["runCode"] else ""))
    return "\n".join(lines)


def _recent_run(mode, run):
    # Keep the standalone records CLI and native build kit independent of the GUI.
    from launcher.modes import MODES as presets, TRAINED_RIVALS, TWISTS, encode_run_code, normalize_config

    f = run[-1]
    cfg = {key.lower(): value for key, value in _replay_rules(f).items()}
    ai = cfg.pop("ai")
    rivals = ai + "_base" if ai in TRAINED_RIVALS else ai.removesuffix("+")
    # Match Setup::identify when the Classic record has no launcher tab.
    doubles = cfg["stages"] == "competitive" and cfg["goals"] == "doubles"
    preset = CAMPAIGNS[f.campaign] if f.campaign else ("doubles" if doubles else "allstar")
    cfg.update(mode=preset, boss_mode=BOSS_MODES[f.boss_mode], pro_speed=PRO_SPEEDS[f.pro_speed],
               rivals="original" if ai == "vanilla" else rivals, special=SPECIAL[f.special],
               twists=[name for i, name in enumerate(TWISTS) if f.twist_mask & (1 << i)],
               friendly_fire=not (f.modifiers & 1), launch=LAUNCH_MODES[f.modifiers // 2])
    picks = _picks(run)
    if f.solo_format:
        cfg.update(partner_mode="none", solo_scaling=("1v1", "outnumbered")[f.solo_format - 1])
    elif mode == "solo":
        cfg["partner_mode"] = "pro" if f.pro_partner else "cpu"
        if picks[1] >= 0:
            cfg["partner"] = picks[1]
    else:
        cfg["partner_mode"] = "pro"  # Original dormant co-op Run Code choice.
    cfg = normalize_config(cfg)
    team = _team_label(mode, f)
    label = CAMPAIGN_LABELS[f.campaign] + " · " + team if f.campaign else team
    stats = _team_stats(run, picks)
    details = dict(difficulty=DIFFICULTIES[f.difficulty], length=f.length, wins=rank(run)[0],
                   victory=bool(f.victory), seed=f.seed, fighters=[FIGHTERS[i] for i in picks if i >= 0],
                   teamStats=stats, highlights=list(_highlights(run, stats)),
                   build=_build(f.upgrades, f.solo_format) if f.campaign == 2 else None)
    if f.solo_format:
        details["soloFormat"] = f.solo_format
    card = dict(details, mode=preset, modeName=presets[preset]["name"], team=team,
                attempts=len(run), outcome="Victory" if f.victory else "Defeat" if not f.survivors else "Incomplete",
                runCode=encode_run_code(cfg, play_kind=mode))
    card["cardText"] = _card_text(card)
    return dict(details, mode=mode, modeLabel=label, config=cfg, runCard=card, cardText=card["cardText"])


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


def _build(mask, solo_format=0):
    gear = [name for bit, name in enumerate(UPGRADES) if mask & (1 << bit)]
    owned = set(gear)
    combos = {
        "Juggernaut": {"Glass Cannon", "Titan Armor"} <= owned,
        "Last Stand": "Clutch Fang" in owned and not owned.isdisjoint(("Second Wind", "Rescue Bell")),
        "Blood Rush": {"Vampire Fang", "Clutch Fang"} <= owned,
        "Second Serving": {"Herbal Tea", "Team Spirit"} <= owned,
        "Golden Age": {"Coin Pouch", "Bounty Hunter"} <= owned,
        "Unbreakable": {"Iron Anchor", "Titan Armor"} <= owned,
        "Crimson Pact": {"Blood Oath", "Vampire Fang"} <= owned,
        "High Roller": "Fragile Crown" in owned and not owned.isdisjoint(("Coin Charm", "Merchant's Crest")),
        "Overdrive": {"Momentum Band", "Power Badge"} <= owned,
    }
    if solo_format:
        gear = ["Fighting Spirit" if name == "Team Spirit" else name for name in gear]
    return dict(mask=mask, upgrades=gear, cursed=[name for name in CURSED_UPGRADES if name in owned],
                synergies=[name for name, active in combos.items() if active])


def _winning_builds(runs):
    for (_, mode, _), run in reversed(runs.items()):
        f = run[-1]
        if f.victory and f.campaign == 2:
            yield dict(seed=f.seed, mode=mode, difficulty=DIFFICULTIES[f.difficulty], length=f.length,
                       **_build(f.upgrades, f.solo_format))


def career_summary(root):
    """Collect newly confirmed fights and expose the same local credit as the lobby."""
    career = _load_career(root)
    by_mode = {name: dict(runs=0, clears=0, wins=0, bestProgress=0) for name in CAMPAIGNS}
    for run in career.runs.values():
        stats = by_mode[CAMPAIGNS[run[-1].campaign]]
        wins = rank(run)[0]
        stats["runs"] += 1
        stats["clears"] += run[-1].victory
        stats["wins"] += wins
        stats["bestProgress"] = max(stats["bestProgress"], wins)
    recent = [_recent_run(key[1], career.runs[key]) for key in reversed(list(career.runs)[-10:])]
    return {
        "byMode": by_mode,
        "roguelikeBuilds": list(islice(_winning_builds(career.runs), 10)),
        "sky": _sky(root, career),
        "recentRuns": recent,
        "latestRunCard": recent[0]["runCard"] if recent else None,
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
            "runs": len(career.runs), "clears": career.clears, "wins": career.wins,
            "fights": sum(map(len, career.runs.values())),
            "bestProgress": max((rank(run)[0] for run in career.runs.values()), default=0),
        },
        "personalBests": [f"{line} · {AI[f.ai]} · {_finale_label(f)}"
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
        return TITLE + "\n\nFinish a campaign fight to start your record."
    summary = "   /   ".join((count(wins, "win"), count(clears, "clear"), count(bonuses, "bonus Heart")))
    if lobby:
        mask = sum(1 << i for i, (_, _, earned) in zip(MEDAL_BITS, milestones, strict=True) if earned)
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
        goals = "Solo" if f.solo_format and GOALS[f.goals] != "Off" else GOALS[f.goals]
        output.extend([
            f"  {line}",
            f"    {STAGES[f.stages]} stages, {AI[f.ai]} AI, {items}, {LINEUPS[f.lineup]} lineup, {goals} goals, {_finale_label(f)} finale",
            f"    {replay_command(mode, f)}",
        ])
    builds = list(islice(_winning_builds(runs), 10))
    if builds:
        output.extend(["", "WINNING ROGUELIKE BUILDS"])
        for build in builds:
            gear = ", ".join(build["upgrades"]) or "No upgrades"
            output.append(f"  Seed {build['seed']}   /   {gear}")
            if build["synergies"]:
                output.append("    " + ", ".join(build["synergies"]))
    output.extend(["", "MILESTONES"])
    output.extend(f"  [{'x' if earned else ' '}] {name:<14} {goal}" for name, goal, earned in milestones)
    return "\n".join(output)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--data-dir", type=Path, default=ROOT, help="Read records from an isolated launcher data directory")
    action = parser.add_mutually_exclusive_group()
    action.add_argument("--import-solo", type=Path, metavar="FOLDER")
    action.add_argument("--register", nargs=3, metavar=("FOLDER", "SETTINGS", "MODE"))
    parser.add_argument("--lobby", action="store_true", help="Print medals|fighter clears|summary")
    args = parser.parse_args()
    if args.register:
        args.register[0] = Path(args.register[0]).resolve()
    try:
        print(main_view(args.data_dir.resolve(), args.register, args.import_solo, lobby=args.lobby))
    except (OSError, sqlite3.Error, ValueError) as exc:
        parser.exit(1, f"Career records unavailable. {exc}\n")
