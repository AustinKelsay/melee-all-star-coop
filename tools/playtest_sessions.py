"""One private desktop session for the playtest suite."""
import argparse
import json
from pathlib import Path
import re
import signal
import subprocess
import sys
import time

from classic_opener import game_start
from mistral_playtest import MODEL, ROOT, Player, ask, decision, private_game, version

GOALS = {"trophies": "Find the 3D trophy collection.",
         "hard": "Play Solo. Change only the difficulty to Hard and apply it.",
         "green": "Start a Solo fight as green Fox.",
         "partner": "Start a Solo fight with a CPU teammate."}
KEYS = (*"wasdfghyp12qr", "escape", "return")


def blind_prompt(goal, history):
    # Previous guesses about a screen can be wrong. Retain only real inputs.
    previous = ", ".join(step["action"] for step in history[-8:]) or "none"
    return (f"Play the game as P1. Goal: {GOALS[goal]} Previous keys: {previous}. "
            "Use the current screenshot. Check the highlighted selection and visible key labels. "
            "Take one step toward the goal. Avoid unrelated settings. Stay offline. "
            "WASD move up/left/down/right. Choose one key from "+", ".join(KEYS)+
            ', or blocked if stuck. Reply ONLY with JSON in this order: '
            '{"seen":"selection, next step or confusing UI in 12 words or less","action":"one lowercase key"}')


def achieved(goal, log, room=None):
    if goal == "trophies":
        return "Last Heart game page 13" in log and "Last Heart live model " in log
    log = log.rsplit("continuous: roster ", 1)[-1]
    if not re.match(r"solo \d+ seed \d+ practice 0", log):
        return False
    if goal == "hard":
        return bool(re.search(r"play: settings \d+ Hard ", log))
    if not room or "online frame 180 wall" not in log:
        return False
    for side in ("0", "1"):
        raw = (room/side/"Encounter-001.slp").read_bytes()
        p1 = game_start(raw)+0x65
        p2 = p1+0x24
        if goal == "green" and (raw[p1], raw[p1+3], raw[p1+9]) != (2, 3, 0):
            return False
        if goal == "partner" and (raw[p2+1] != 1 or raw[p2+9] != raw[p1+9]):
            return False
    return True


def blind(g, args, report):
    history = report["observations"]
    retry = False
    for i in range(args.max_decisions):
        frame = g.snap(f"{i:02}-choice")
        prompt = blind_prompt(args.case, history)
        report["requests"] += 1
        entry = {"frame":frame.name, "prompt":prompt}
        try:
            raw = ask(frame, prompt, min(45, max(.1, g.end-time.monotonic())))
            entry["reply"] = raw[:800]
            item = decision(raw, KEYS)
        except (subprocess.TimeoutExpired, ValueError) as exc:
            entry["error"] = type(exc).__name__
            if retry or i+1 == args.max_decisions:
                raise
            retry = True
            continue
        finally:
            with (g.out/"decisions.jsonl").open("a") as f:
                print(json.dumps(entry), file=f)
        retry = False
        history.append(item)
        report.setdefault("decision_frames", []).append(frame.name)
        key = item["action"]
        print(frame.name, key, item["seen"], flush=True)
        if key == "blocked":
            raise RuntimeError("Player reported being stuck")
        on_roster = g.log().rsplit("Last Heart game page ",1)[-1].startswith("4\n")
        code = {"escape":"Escape", "return":"Return"}.get(key,key)
        g.tap(code, .24 if key in "wasd" and on_roster else .14)
        time.sleep(.95)
        log = g.log()
        if achieved(args.case, log):
            time.sleep(.7)
            g.snap("goal")
            return
        if "play: screen 1 ballot" in log:
            g.wait(lambda: "online frame 180 wall" in g.log(), "No combat", 65)
            g.snap("fight")
            # End the opening stock through normal inputs to finalize both recordings.
            if args.case in ("partner", "green"):
                g.tap("a", 4)
                room = g.path.parents[1]
                g.wait(lambda: all((room/s/"Encounter-001.slp").exists() for s in ("0","1")),
                       "No replay proof", 95)
                if achieved(args.case, g.log(), room):
                    report["matching_starts"] = 2
                    return
            raise RuntimeError("Started a fight without meeting the requested goal")
    g.snap("last")
    raise RuntimeError("Goal not reached within decision limit")


def tour(g):
    # Same inputs, at both sizes. No room creation or external connections.
    for size in ((1152,648), (800,600)):
        w, h = size
        g.window.configure(width=w, height=h)
        g.d.sync()
        g.wait(lambda: (g.child.get_geometry().width, g.child.get_geometry().height) == size, "Resize")
        def shot(name, keys="", page=1):
            for key in keys.split():
                g.tap(key)
            # The four Rules rows slide in with staggered delays. Allow for
            # the slow software renderer at the roster-to-Rules transition.
            time.sleep(2.25 if name == "rules" else 1.15)
            g.snap(f"{w}-{name}")
            pages = re.findall(r"Last Heart game page (\d+)", g.log())
            if page and int(pages[-1]) != page:
                raise RuntimeError(f"Expected {name} on page {page}, got {pages[-1]}")
        shot("home")
        shot("options", "w f")
        shot("items-before", "s")
        shot("items-after", "d")
        shot("items-restored", "a")
        shot("collection", "g w f")
        shot("career", "f", 14)
        shot("medals", "d", 14)
        shot("history", "d", 14)
        shot("skies", "d", 14)
        # Career remembers its tab. Wrap back to Records for the second size.
        shot("trophies", "d g s f", 13)
        shot("zoom", "f", 13)
        shot("practice", "g s f")
        shot("online", "g g w f")
        shot("host", "f")
        shot("join", "g s f")
        shot("roster", "Escape g w w f", 4)
        shot("rules", "y", 2)
        shot("team", "2", 2)
        shot("encounters", "2", 2)
        shot("cancel", "g", 4)
        previous = len(g.log())
        g.tap("g", 1.4)
        g.wait(lambda: "continuous: home" in g.log()[previous:], "Home after Solo")
        time.sleep(.8)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("case", choices=["tour", "opener", "campaign", *GOALS])
    p.add_argument("out", type=Path)
    p.add_argument("--variant", type=int, choices=range(3), default=0)
    p.add_argument("--max-decisions", type=int, default=14)
    p.add_argument("--max-seconds", type=int, default=240)
    p.add_argument("--record", action="store_true")
    p.add_argument("--scripted", action="store_true")
    args = p.parse_args()
    if (not 1 <= args.max_decisions <= 60 or not 15 <= args.max_seconds <= (3600 if args.case=="campaign" else 900)
            or (args.out.exists() and any(p.name != "run.log" for p in args.out.iterdir()))):
        p.error("Use a fresh capture directory and bounded session limits")
    if args.case == "campaign" and args.variant:
        p.error("Campaign sessions use the Normal Solo rules")
    if args.case in GOALS and args.scripted:
        p.error("Blind sessions need a live player")
    args.out = args.out.resolve()
    args.out.mkdir(mode=0o700, parents=True, exist_ok=True)
    args.focus = ""
    sys.path.insert(0, str(ROOT/"tests"))
    start = time.monotonic()
    report = dict(status="incomplete", case=args.case, build=version(), requests=0, observations=[],
                  model=None if args.scripted or args.case=="tour" else MODEL, variant=args.variant)
    signal.signal(signal.SIGTERM, signal.default_int_handler)
    try:
        with private_game(args.out, start+args.max_seconds, args.record, opener=args.case in ("opener","campaign")) as g:
            try:
                if args.case == "tour":
                    tour(g)
                elif args.case == "campaign":
                    from mistral_campaign import Campaign
                    Campaign(g, args, report).run()
                elif args.case == "opener":
                    Player(g, args, report).run()
                else:
                    blind(g, args, report)
            except Exception:
                if g.proc.poll() is None and time.monotonic()<g.end:
                    g.snap("failure")
                raise
        report["status"] = "passed"
    except (Exception, KeyboardInterrupt) as exc:
        report["error"] = type(exc).__name__+" "+str(exc)[:320]
    finally:
        report["seconds"] = round(time.monotonic()-start, 1)
        (args.out/"report.json").write_text(json.dumps(report, indent=2)+"\n")
        print(report["status"], report.get("error", ""), flush=True)
    return int(report["status"] != "passed")


if __name__ == "__main__":
    sys.exit(main())
