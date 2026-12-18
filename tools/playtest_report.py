"""Private, read-only playtest telemetry summary from confirmed local session logs.

Reads existing .local/arena logs without modifying files or writing career data.
Never emits filesystem paths, session folder names, UUIDs, or raw log lines.
"""
from __future__ import annotations

import argparse
from collections import Counter, defaultdict
from dataclasses import asdict, dataclass, field
import json
from pathlib import Path
import re
from typing import Iterable

from records import DIFFICULTIES, parse_record

ROOT = Path(__file__).resolve().parents[1] / ".local" / "arena"
TITLE = "THE LAST HEART   /   PLAYTEST REPORT"

UPGRADES = (
    "Herbal Tea",
    "Coin Pouch",
    "Second Wind",
    "Shared Heart",
    "Team Spirit",
    "Heart Seed",
    "Coin Charm",
    "Rescue Bell",
    "Power Badge",
    "Glass Cannon",
    "Titan Armor",
    "Clutch Fang",
    "Vampire Fang",
    "Bounty Hunter",
    "Twin Shield",
    "Merchant's Crest",
)
OPENING_DIFFICULTY = {1: "Easy", 3: "Normal", 5: "Hard", 7: "Very Hard"}
ORIGINS = ("human", "scripted", "assisted")

RE_CLASSIC = re.compile(
    r"^classic: seed (\d+) game (\d+) fight (\d+)/(\d+) stage (\d+) pair (\d+) (\d+) level (\d+) hearts (\d+)$"
)
RE_JOURNEY_MODE = re.compile(r"^journey: (Adventure|Roguelike) seed (\d+)$")
RE_LINEUP = re.compile(r"^lineup: (\S+) goals (\S+) finale (.+)$")
RE_SETTINGS = re.compile(
    r"^play: settings (\d+) (Easy|Normal|Hard|Very Hard) (Home mix|Classic Variety|Classic Chaos|\S+) (\S+) (Scrambles Only|\S+) "
    r"partner \d+ level (?:Pro|[1-9]) (\S+) (\S+) (.+)$"
)
RE_GAME_PORT = re.compile(r"^coop: game (\d+) port ([01]) stocks ([01]) sync ([01]) percent (\d+)$")
RE_CARRYOVER = re.compile(r"^classic: carryover game (\d+) damage (\d+) (\d+)$")
RE_NEXT = re.compile(r"^coop: next A (\d+) B (\d+) hearts (\d+)$")
RE_CHALLENGE = re.compile(r"^challenge: game (\d+) (.+?) (earned|missed) hearts (\d+) total (\d+)$")
RE_ADV_WIN = re.compile(r"^journey: win (\d+) prize (\d+) recovery ([01]) damage (\d+) (\d+) hearts (\d+)$")
RE_ROGUE_WIN = re.compile(
    r"^journey: win (\d+) income (\d+) coins (\d+) seed heart (\d+) damage (\d+) (\d+) hearts (\d+)$"
)
RE_ROGUE_EFFECTS = re.compile(r"^journey: effects (\d+) bounty (\d+) charm (\d+) bell (\d+)$")
RE_STEP = re.compile(
    r"^journey: step ([123]) ballot (\d+) (agreed|split) pick (-?\d+) fight (\d+) "
    r"stage (\d+) CPUs (\d+) (\d+) level (\d+) goal (\d+) damage (\d+) (\d+) hearts (\d+)(?: path ([A-Z]+))?$"
)
RE_BALANCE = re.compile(
    r"^journey: balance ballot (\d+) coins (\d+) earned (\d+) upgrades (\d+) seed wins (\d+)$"
)
RE_VISIT = re.compile(r"^sanctuary: visit (\d+) before fight (\d+) hearts (\d+)$")
RE_CONTINUE = re.compile(r"^play: continue fight (\d+) after game (\d+)$")
RE_CAPTAIN = re.compile(r"^captain: game (\d+) leader (\d+) stocks (\d+) (\d+)$")
RE_GC_CONNECTED = re.compile(r"^(?:gc adapter: port [1-4] connected|solo: P1 GC port [1-4],|play: local GC port [1-4]$)")
RE_CAREER = re.compile(r"^[0-9a-f]{32} (solo|native|local)\n?$")


@dataclass
class RunSummary:
    origin: str
    campaign: str = "Classic"
    play_mode: str = "unknown"
    difficulty: str = "Unknown"
    length: int = 0
    seed: int = 0
    lineup: str = ""
    goals: str = ""
    finale: str = ""
    practice_fight: bool = False
    outcome: str = "incomplete"
    fights_reached: int = 0
    fights_won: int = 0
    total_attempts: int = 0
    continues: int = 0
    first_defeat_fight: int | None = None
    attempts_by_fight: dict[int, int] = field(default_factory=dict)
    captain_attempts: int = 0
    captain_wins: int = 0
    goals_earned: int = 0
    goals_missed: int = 0
    starting_hearts: int = 0
    hearts_earned: int = 0
    hearts_spent: int = 0
    hearts_zero_benefit: int = 0
    total_heart_heal_pct: int = 0
    rests_saved: int = 0
    hearts_remaining: int = 0
    first_heart_spent_before_fight: int | None = None
    split_votes: int = 0
    forks_left: int = 0
    forks_right: int = 0
    spring_heals: int = 0
    spring_heal_pct: int = 0
    shrines_taken: int = 0
    refuges_taken: int = 0
    gauntlets_taken: int = 0
    caches_taken: int = 0
    summit_recoveries: int = 0
    shop_purchases: int = 0
    shop_saves: int = 0
    shop_rerolls: int = 0
    event_gifts: int = 0
    team_meals: int = 0
    team_meal_heal_pct: int = 0
    spare_hearts: int = 0
    upgrades_acquired: list[str] = field(default_factory=list)
    coins_earned: int = 0
    coins_spent: int = 0
    coins_remaining: int = 0
    bounty_coins: int = 0
    charm_triggers: int = 0
    charm_heal_pct: int = 0
    bell_triggers: int = 0
    bell_heal_pct: int = 0
    heart_seed_hearts: int = 0
    seats_matched: bool | None = None


def classify_session(folder: Path, text: str) -> tuple[str, str]:
    """Return (origin, play_mode) from non-sensitive session markers."""
    inp_path = folder / "0" / "input.txt"
    inp = inp_path.read_text(errors="replace") if inp_path.is_file() else ""
    assisted = ("@loop" in inp) or ("coop: synthetic first win" in text)
    virtual = (
        folder.name.startswith("run.")
        or "opengl: WARNING software rendering (llvmpipe" in text
        or "audio: dummy (" in text
    )
    has_gc = bool(RE_GC_CONNECTED.search(text))
    career_mode = None
    career_path = folder / "career"
    if career_path.is_file():
        m = RE_CAREER.match(career_path.read_text(errors="replace"))
        if m:
            career_mode = m.group(1)

    if assisted:
        origin = "assisted"
    elif virtual and not has_gc and not career_mode:
        origin = "scripted"
    else:
        origin = "human"

    if career_mode:
        play_mode = career_mode
    elif folder.name.startswith("native."):
        play_mode = "native"
    elif "solo: P1 GC port " in text:
        play_mode = "solo"
    elif "play: local GC port " in text:
        play_mode = "local"
    else:
        play_mode = "unknown"

    return origin, play_mode


def _confirmed_signature(text: str) -> list[str]:
    pattern = re.compile(
        r"^(?:classic: (?:seed|carryover)|coop: game|coop: next|challenge:|journey: (?:step|win|balance|effects))[^\r\n]*",
        re.M,
    )
    split = re.compile(r"^(journey: step \d+ ballot \d+ split pick )(-?\d+) ")
    sync = re.compile(r"^(coop: game \d+ port [01] stocks 0 sync )[01]( percent 0)$")
    rows = []
    for row in pattern.findall(text):
        row = split.sub(r"\g<1>- ", row)
        row = sync.sub(r"\g<1>-\2", row)
        rows.append(row)
    return rows


def decode_upgrades(mask: int) -> list[str]:
    return [name for idx, name in enumerate(UPGRADES) if mask & (1 << idx)]


def parse_runs(text: str, *, origin: str, play_mode: str = "unknown", seats_matched: bool | None = None) -> list[RunSummary]:
    """Parse one or more confirmed Runs from a seat-0 session log."""
    lines = text.splitlines()
    if text and not text.endswith("\n") and lines:
        lines = lines[:-1]

    runs: list[RunSummary] = []
    cur: RunSummary | None = None
    session_campaign = "Classic"
    pending_settings: dict[str, str] = {}
    pending_lineup: tuple[str, str, str] = ("", "", "")

    # Per-run transient state
    cur_game = 0
    cur_fight = 0
    force_new_run = False
    captain_games: set[int] = set()
    port_results: dict[int, dict[int, tuple[int, int]]] = defaultdict(dict)
    evaluated_games: set[int] = set()
    adv_prized_games: set[int] = set()
    damage_a = 0
    damage_b = 0
    hearts = 0
    upcoming_fight = 1
    prev_coins = 0
    prev_upgrade_mask = 0
    last_step_kind = 0
    last_step_pick = -1
    last_step_agreed = False
    last_step_ballot = -1

    def start_run(seed: int, fight: int, length: int, level: int, opening_hearts: int) -> RunSummary:
        nonlocal damage_a, damage_b, hearts, upcoming_fight, prev_coins, prev_upgrade_mask
        nonlocal last_step_kind, last_step_pick, last_step_agreed, last_step_ballot
        nonlocal evaluated_games, adv_prized_games, port_results
        r = RunSummary(
            origin=origin,
            campaign=session_campaign,
            play_mode=play_mode,
            difficulty=pending_settings.get("difficulty") or OPENING_DIFFICULTY.get(level, "Unknown"),
            length=length,
            seed=seed,
            lineup=pending_lineup[0] or pending_settings.get("lineup", ""),
            goals=pending_lineup[1] or pending_settings.get("goals", ""),
            finale=pending_lineup[2] or pending_settings.get("finale", ""),
            practice_fight=(fight > 1),
            starting_hearts=opening_hearts,
            hearts_remaining=opening_hearts,
            seats_matched=seats_matched,
        )
        runs.append(r)
        damage_a = 0
        damage_b = 0
        hearts = opening_hearts
        upcoming_fight = fight
        prev_coins = 0
        prev_upgrade_mask = 0
        last_step_kind = 0
        last_step_pick = -1
        last_step_agreed = False
        last_step_ballot = -1
        evaluated_games = set()
        adv_prized_games = set()
        captain_games = set()
        port_results = defaultdict(dict)
        return r

    for line in lines:
        if m := RE_SETTINGS.match(line):
            pending_settings = {
                "difficulty": m.group(2),
                "lineup": m.group(6),
                "goals": m.group(7),
                "finale": m.group(8),
            }
            continue

        if m := RE_JOURNEY_MODE.match(line):
            session_campaign = m.group(1)
            if cur is not None and cur.total_attempts == 0:
                cur.campaign = session_campaign
            continue

        if m := RE_LINEUP.match(line):
            pending_lineup = (m.group(1), m.group(2), m.group(3))
            if cur is not None and cur.total_attempts == 0:
                cur.lineup, cur.goals, cur.finale = pending_lineup
            continue

        if line == "play: return to character select" or line.startswith("play: retry after game "):
            force_new_run = True
            continue

        if m := RE_CAPTAIN.match(line):
            captain_games.add(int(m.group(1)))
            continue

        if m := RE_CLASSIC.match(line):
            seed, game, fight, length, _stage, _c0, _c1, level, h = map(int, m.groups())
            new_run = (
                cur is None
                or force_new_run
                or cur.outcome in ("victory", "defeat", "interrupted")
                or (fight == 1 and cur.fights_reached > 1)
                or seed != cur.seed
                or length != cur.length
            )
            if new_run:
                was_captain = game in captain_games
                cur = start_run(seed, fight, length, level, h)
                if was_captain:
                    captain_games.add(game)
                force_new_run = False
            cur_game = game
            cur_fight = fight
            upcoming_fight = fight
            hearts = h
            cur.hearts_remaining = h
            cur.fights_reached = max(cur.fights_reached, fight)
            cur.total_attempts += 1
            cur.attempts_by_fight[fight] = cur.attempts_by_fight.get(fight, 0) + 1
            if game in captain_games:
                cur.captain_attempts += 1
            continue

        if cur is None:
            continue

        if line.startswith("record: v"):
            record = parse_record(line.encode())
            if record and record.difficulty < len(DIFFICULTIES):
                cur.difficulty = DIFFICULTIES[record.difficulty]
            continue

        if m := RE_GAME_PORT.match(line):
            game, port, stocks, _sync, pct = map(int, m.groups())
            port_results[game][port] = (stocks, pct)
            if len(port_results[game]) == 2 and game not in evaluated_games:
                evaluated_games.add(game)
                s0, p0 = port_results[game][0]
                s1, p1 = port_results[game][1]
                survivors = s0 + s1
                if survivors > 0:
                    cur.fights_won += 1
                    if game in captain_games:
                        cur.captain_wins += 1
                    # Default Classic carryover before Sanctuary / journey overrides
                    damage_a = p0 if s0 else 100
                    damage_b = p1 if s1 else 100
                    upcoming_fight = min(cur.length, cur_fight + 1)
                else:
                    if cur.first_defeat_fight is None:
                        cur.first_defeat_fight = cur_fight
                    damage_a = 0
                    damage_b = 0
            continue

        if m := RE_CARRYOVER.match(line):
            if int(m[1]) == cur_game:
                damage_a, damage_b = int(m[2]), int(m[3])
            continue

        if m := RE_CONTINUE.match(line):
            cur.continues += 1
            cur.outcome = "incomplete"
            damage_a = 0
            damage_b = 0
            continue

        if m := RE_ADV_WIN.match(line):
            game, prize, recovery, da, db, h = map(int, m.groups())
            cur.campaign = "Adventure"
            adv_prized_games.add(game)
            cur.hearts_earned += prize
            cur.summit_recoveries += recovery
            damage_a, damage_b, hearts = da, db, h
            cur.hearts_remaining = h
            continue

        if m := RE_ROGUE_EFFECTS.match(line):
            _game, bounty, charm, bell = map(int, m.groups())
            cur.campaign = "Roguelike"
            cur.bounty_coins += bounty
            if charm > 0:
                cur.charm_triggers += 1
                cur.charm_heal_pct += charm
            if bell > 0:
                cur.bell_triggers += 1
                cur.bell_heal_pct += bell
            continue

        if m := RE_ROGUE_WIN.match(line):
            _game, income, coins, seed_heart, da, db, h = map(int, m.groups())
            cur.campaign = "Roguelike"
            cur.coins_earned += income
            cur.coins_remaining = coins
            prev_coins = coins
            if seed_heart > 0:
                cur.heart_seed_hearts += seed_heart
                cur.hearts_earned += seed_heart
            damage_a, damage_b, hearts = da, db, h
            cur.hearts_remaining = h
            continue

        if m := RE_CHALLENGE.match(line):
            game = int(m.group(1))
            status = m.group(3)
            h = int(m.group(4))
            if status == "earned":
                cur.goals_earned += 1
                if game not in adv_prized_games:
                    cur.hearts_earned += 1
            else:
                cur.goals_missed += 1
            hearts = h
            cur.hearts_remaining = h
            continue

        if m := RE_STEP.match(line):
            step_kind = int(m.group(1))
            ballot = int(m.group(2))
            verdict = m.group(3)
            pick = int(m.group(4))
            fight = int(m.group(5))
            da = int(m.group(11))
            db = int(m.group(12))
            h = int(m.group(13))
            last_step_kind = step_kind
            last_step_pick = pick
            last_step_agreed = (verdict == "agreed")
            last_step_ballot = ballot
            upcoming_fight = fight
            if verdict == "split":
                cur.split_votes += 1
                continue
            if step_kind == 1:
                if pick == 0:
                    cur.forks_left += 1
                elif pick == 1:
                    cur.forks_right += 1
                if h > hearts:
                    cur.caches_taken += (h - hearts)
                    cur.hearts_earned += (h - hearts)
                healed = max(0, damage_a - da) + max(0, damage_b - db)
                # Old logs omit the path. Keep their original Spring accounting.
                if m.group(14) == "SHRINE":
                    cur.shrines_taken += 1
                elif m.group(14) == "REFUGE":
                    cur.refuges_taken += 1
                elif m.group(14) == "GAUNTLET":
                    cur.gauntlets_taken += 1
                elif healed > 0:
                    cur.spring_heals += 1
                    cur.spring_heal_pct += healed
            elif step_kind in (2, 3):
                if h > hearts:
                    cur.spare_hearts += (h - hearts)
                    cur.hearts_earned += (h - hearts)
                healed = max(0, damage_a - da) + max(0, damage_b - db)
                if healed > 0:
                    cur.team_meals += 1
                    cur.team_meal_heal_pct += healed
                if step_kind == 3:
                    cur.event_gifts += 1
            damage_a, damage_b, hearts = da, db, h
            cur.hearts_remaining = h
            continue

        if m := RE_BALANCE.match(line):
            ballot, coins, earned, mask, _seed_wins = map(int, m.groups())
            cur.campaign = "Roguelike"
            if last_step_agreed and ballot == last_step_ballot:
                if last_step_kind == 2:
                    # Older builds used pick 2 for Save. Purchases always cost at least one coin.
                    if last_step_pick == 4:
                        cur.shop_rerolls += 1
                    elif coins == prev_coins:
                        cur.shop_saves += 1
                    else:
                        cur.shop_purchases += 1
                if coins < prev_coins:
                    cur.coins_spent += (prev_coins - coins)
                elif coins > prev_coins and last_step_kind == 3:
                    cur.coins_earned += (coins - prev_coins)
                new_bits = mask & ~prev_upgrade_mask
                if new_bits:
                    cur.upgrades_acquired.extend(decode_upgrades(new_bits))
            prev_coins = coins
            prev_upgrade_mask = mask
            cur.coins_remaining = coins
            cur.coins_earned = max(cur.coins_earned, earned)
            continue

        if m := RE_VISIT.match(line):
            _visit, fight, h = map(int, m.groups())
            upcoming_fight = fight
            hearts = h
            cur.hearts_remaining = h
            continue

        if line.startswith(("sanctuary: split ballot ", "coop: split vote ")):
            cur.split_votes += 1
            continue

        if m := RE_NEXT.match(line):
            na, nb, nh = map(int, m.groups())
            if nh < hearts:
                spent = hearts - nh
                cur.hearts_spent += spent
                healed = max(0, damage_a - na) + max(0, damage_b - nb)
                cur.total_heart_heal_pct += healed
                if healed == 0:
                    cur.hearts_zero_benefit += spent
                if cur.first_heart_spent_before_fight is None:
                    cur.first_heart_spent_before_fight = upcoming_fight
            elif hearts > 0:
                cur.rests_saved += 1
            damage_a, damage_b, hearts = na, nb, nh
            cur.hearts_remaining = nh
            continue

        if line == "coop: victory":
            cur.outcome = "victory"
            continue
        if line == "coop: defeat":
            cur.outcome = "defeat"
            continue
        if line == "coop: interrupted" or line.startswith("coop: peer left at Rest, interrupted"):
            if cur.outcome == "incomplete":
                cur.outcome = "interrupted"
            continue

    return runs


def iter_session_folders(root: Path) -> Iterable[Path]:
    """Yield session folders containing seat-0 output, oldest to newest."""
    if (root / "0" / "output").is_file():
        yield root
        return
    if not root.is_dir():
        return
    folders = [d for d in root.iterdir() if d.is_dir() and (d / "0" / "output").is_file()]
    folders.sort(key=lambda d: (d / "0" / "output").stat().st_mtime)
    yield from folders


def campaign_log(seat: Path) -> Path:
    # Windows separates campaign stderr from engine stdout.
    campaign = seat / "campaign.log"
    return campaign if campaign.is_file() else seat / "output"


def session_runs(folder: Path, log: Path) -> list[RunSummary]:
    """Read a local pair, a Linux online seat, or a flat Windows online session."""
    text = log.read_text(errors="replace")
    if "classic: seed " not in text:
        return []
    origin, mode = classify_session(folder, text)
    matched = None
    other = campaign_log(folder / "1")
    if log.parent == folder / "0" and other.is_file():
        peer = other.read_text(errors="replace")
        if "classic: seed " in peer:
            matched = _confirmed_signature(text) == _confirmed_signature(peer)
    elif log.parent != folder / "0":
        mode = "native"
    return parse_runs(text, origin=origin, play_mode=mode, seats_matched=matched)


def collect_runs(root: Path, *, origin: str = "all", campaign: str = "all") -> list[RunSummary]:
    collected = []
    for folder in iter_session_folders(root):
        for run in session_runs(folder, campaign_log(folder / "0")):
            if origin != "all" and run.origin != origin:
                continue
            if campaign != "all" and run.campaign.lower() != campaign.lower():
                continue
            collected.append(run)
    return collected


def aggregate(runs: list[RunSummary]) -> dict[str, object]:
    by_origin = Counter(r.origin for r in runs)
    by_campaign = Counter(r.campaign for r in runs)
    outcomes = Counter(r.outcome for r in runs)
    upgrades = Counter(u for r in runs for u in r.upgrades_acquired)
    defeat_fights = Counter(r.first_defeat_fight for r in runs if r.first_defeat_fight is not None)
    first_spend = Counter(r.first_heart_spent_before_fight for r in runs if r.first_heart_spent_before_fight is not None)
    return {
        "total_runs": len(runs),
        "by_origin": dict(by_origin),
        "by_campaign": dict(by_campaign),
        "outcomes": dict(outcomes),
        "hearts_earned": sum(r.hearts_earned for r in runs),
        "hearts_spent": sum(r.hearts_spent for r in runs),
        "hearts_zero_benefit": sum(r.hearts_zero_benefit for r in runs),
        "total_heart_heal_pct": sum(r.total_heart_heal_pct for r in runs),
        "rests_saved": sum(r.rests_saved for r in runs),
        "hearts_left_at_defeat": [r.hearts_remaining for r in runs if r.outcome == "defeat"],
        "hearts_left_at_victory": [r.hearts_remaining for r in runs if r.outcome == "victory"],
        "continues": sum(r.continues for r in runs),
        "split_votes": sum(r.split_votes for r in runs),
        "forks_left": sum(r.forks_left for r in runs),
        "forks_right": sum(r.forks_right for r in runs),
        "spring_heals": sum(r.spring_heals for r in runs),
        "refuges_taken": sum(r.refuges_taken for r in runs),
        "shrines_taken": sum(r.shrines_taken for r in runs),
        "gauntlets_taken": sum(r.gauntlets_taken for r in runs),
        "caches_taken": sum(r.caches_taken for r in runs),
        "summit_recoveries": sum(r.summit_recoveries for r in runs),
        "shop_purchases": sum(r.shop_purchases for r in runs),
        "shop_saves": sum(r.shop_saves for r in runs),
        "shop_rerolls": sum(r.shop_rerolls for r in runs),
        "event_gifts": sum(r.event_gifts for r in runs),
        "bounty_coins": sum(r.bounty_coins for r in runs),
        "charm_triggers": sum(r.charm_triggers for r in runs),
        "charm_heal_pct": sum(r.charm_heal_pct for r in runs),
        "bell_triggers": sum(r.bell_triggers for r in runs),
        "bell_heal_pct": sum(r.bell_heal_pct for r in runs),
        "heart_seed_hearts": sum(r.heart_seed_hearts for r in runs),
        "upgrades": dict(upgrades.most_common()),
        "first_defeat_fights": dict(sorted(defeat_fights.items())),
        "first_heart_spent_before_fight": dict(sorted(first_spend.items())),
        "seat_mismatches": sum(1 for r in runs if r.seats_matched is False),
    }


def _fmt_group(name: str, runs: list[RunSummary], limit: int) -> list[str]:
    agg = aggregate(runs)
    lines = [
        f"{name.upper()} ({len(runs)} runs)",
        f"  Campaigns  : " + ", ".join(f"{k} {v}" for k, v in sorted(agg["by_campaign"].items())),
        f"  Outcomes   : " + ", ".join(f"{k} {v}" for k, v in sorted(agg["outcomes"].items())),
        f"  Hearts     : earned {agg['hearts_earned']}  |  spent {agg['hearts_spent']} "
        f"(zero-benefit {agg['hearts_zero_benefit']}, healed {agg['total_heart_heal_pct']}%)  |  "
        f"saved at Rest {agg['rests_saved']}",
        f"  Retries    : continues {agg['continues']}  |  split votes {agg['split_votes']}  |  "
        f"seat mismatches {agg['seat_mismatches']}",
    ]
    if agg["first_defeat_fights"]:
        fights = ", ".join(f"F{k}:{v}" for k, v in agg["first_defeat_fights"].items())
        lines.append(f"  1st defeat : {fights}")
    if agg["first_heart_spent_before_fight"]:
        spends = ", ".join(f"before F{k}:{v}" for k, v in agg["first_heart_spent_before_fight"].items())
        lines.append(f"  1st Heart  : {spends}")
    if agg["forks_left"] or agg["forks_right"]:
        lines.append(
            f"  Branches   : left {agg['forks_left']} / right {agg['forks_right']}  |  "
            f"Springs {agg['spring_heals']}  Caches {agg['caches_taken']}  Summits {agg['summit_recoveries']}  "
            f"Refuges {agg['refuges_taken']}  Shrines {agg['shrines_taken']}  Gauntlets {agg['gauntlets_taken']}"
        )
    if agg["shop_purchases"] or agg["shop_saves"] or agg["shop_rerolls"] or agg["event_gifts"] or agg["bounty_coins"]:
        lines.append(
            f"  Roguelike  : bought {agg['shop_purchases']}  saved {agg['shop_saves']}  rerolled {agg['shop_rerolls']}  "
            f"events {agg['event_gifts']}  bounty +{agg['bounty_coins']}c  "
            f"Charm {agg['charm_triggers']} ({agg['charm_heal_pct']}%)  "
            f"Bell {agg['bell_triggers']} ({agg['bell_heal_pct']}%)  "
            f"Seed +{agg['heart_seed_hearts']}H"
        )
        if agg["upgrades"]:
            ups = ", ".join(f"{k} x{v}" for k, v in agg["upgrades"].items())
            lines.append(f"  Upgrades   : {ups}")
    if limit > 0:
        lines.append(f"  Recent {min(limit, len(runs))}:")
        for idx, r in enumerate(runs[-limit:], start=max(1, len(runs) - limit + 1)):
            tag = " [single-fight]" if r.practice_fight else ""
            spend = f" spent {r.hearts_spent}"
            if r.hearts_zero_benefit:
                spend += f" ({r.hearts_zero_benefit} wasted)"
            extra = ""
            if r.campaign == "Roguelike" and r.upgrades_acquired:
                extra = "  [" + ", ".join(r.upgrades_acquired) + "]"
            elif r.campaign == "Adventure" and (r.forks_left or r.forks_right):
                extra = f"  [L{r.forks_left}/R{r.forks_right}]"
            lines.append(
                f"    #{idx:<3} {r.campaign:<9} {r.play_mode:<6} {r.difficulty:<9} "
                f"F{r.fights_reached}/{r.length} ({r.fights_won}W/{r.total_attempts}A) "
                f"{r.outcome:<11} H:{r.starting_hearts}+{r.hearts_earned}{spend}->{r.hearts_remaining} "
                f"cont:{r.continues}{tag}{extra}"
            )
    return lines


def render_text(runs: list[RunSummary], *, limit: int = 8) -> str:
    if not runs:
        return TITLE + "\n\nNo confirmed campaign runs found."
    out = [TITLE, ""]
    for origin in ORIGINS:
        group = [r for r in runs if r.origin == origin]
        if not group:
            continue
        out.extend(_fmt_group(origin, group, limit))
        out.append("")
    return "\n".join(out).rstrip()


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--root", type=Path, default=ROOT, help="Arena root or single session folder")
    parser.add_argument("--origin", choices=(*ORIGINS, "all"), default="all")
    parser.add_argument("--campaign", choices=("classic", "adventure", "roguelike", "all"), default="all")
    parser.add_argument("--limit", type=int, default=8, help="Recent runs to list per origin group (0 hides list)")
    parser.add_argument("--json", action="store_true", dest="as_json", help="Emit sanitized JSON summary")
    args = parser.parse_args(argv)

    runs = collect_runs(args.root, origin=args.origin, campaign=args.campaign)
    if args.as_json:
        payload = {
            "summary": aggregate(runs),
            "by_origin": {
                o: aggregate([r for r in runs if r.origin == o])
                for o in ORIGINS
                if any(r.origin == o for r in runs)
            },
            "runs": [asdict(r) for r in (runs[-args.limit:] if args.limit > 0 else [])],
        }
        print(json.dumps(payload, indent=2, sort_keys=True))
    else:
        print(render_text(runs, limit=args.limit))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
