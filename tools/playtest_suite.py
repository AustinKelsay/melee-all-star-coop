"""Run the local playtest matrix and retain a report even on a failed scenario."""
import argparse
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import signal
import subprocess
import sys
import time

from mistral_playtest import ROOT, version
from playtest_sessions import GOALS

STORE = ROOT/".local/playtests"
DISPLAY = ["xvfb-run", "-a", "-s", "-screen 0 1152x648x24 -nolisten tcp"]
HOME = {"settings": "PARTNER", "couch": "CONTINUOUS", "pause": "PAUSE", "library": "LIBRARY"}
ARENA = {"hearts": "practice", "victory": "clear", "retry": "fight-solo"}
GATE = ["rules", "settings", "couch", "pause", "hearts", "victory", "retry"]
OFFLINE = [*GATE, "library", "tour"]


def job(name, dest, args):
    env = {}
    if name == "rules":
        return ["make", "-s", "test-classic-room"], env, 180
    if name in HOME:
        env.update(COOP_GAME_MENU="1", LAST_HEART_TEST_CAPTURES=str(dest))
        env["COOP_TEST_"+HOME[name]] = "1"
        return [*DISPLAY, sys.executable, "tests/home_window.py"], env, 240
    if name in ARENA:
        if name == "hearts":
            env.update(COOP_TEST_CLASSIC="1", COOP_TEST_HEAL_UNDO="1", COOP_TEST_OBJECTS="1",
                       COOP_TEST_WALK_SPLIT="1", SANCTUARY="walk")
        return [sys.executable, "tools/arena_window.py", ARENA[name]], env, 450
    case = "opener" if name.startswith("soak-") else name
    decisions, seconds = args.decisions, args.seconds
    if case == "campaign":
        decisions, seconds = args.campaign_decisions, args.campaign_seconds
    cmd = [*DISPLAY, sys.executable, "tools/playtest_sessions.py", case, str(dest),
           "--max-decisions", str(decisions), "--max-seconds", str(seconds)]
    if case == "opener":
        cmd.extend(["--variant", str((int(name.split("-")[1])-1)%3)])
    if case in ("opener","campaign") and not args.live:
        cmd.append("--scripted")
    if args.record and case != "tour":
        cmd.append("--record")
    return cmd, env, seconds+40


def run(name, dest, args):
    dest.mkdir(mode=0o700)
    cmd, overrides, limit = job(name, dest, args)
    clean = {k: v for k,v in os.environ.items() if not k.startswith(("COOP_", "LAST_HEART_"))}
    clean.update(PATH=str(ROOT/".local/remote-env/bin")+":"+clean["PATH"], COOP_CAPTURE="1",
                 LAST_HEART_RECORDS_ROOT=str(dest), LAST_HEART_TEST_OFFLINE="1",
                 SDL_VIDEODRIVER="x11", LP_NUM_THREADS="6", PYTHONUNBUFFERED="1", **overrides)
    start = time.monotonic()
    print("Playing", name, flush=True)
    outcome = {"case": name, "status": "incomplete"}
    with (dest/"run.log").open("w") as log:
        with subprocess.Popen(cmd, env=clean, stdout=log, stderr=log, start_new_session=True) as proc:
            try:
                code = proc.wait(limit)
                if code == 0:
                    outcome["status"] = "passed"
                else:
                    outcome["error"] = "Process exit "+str(code)
            except subprocess.TimeoutExpired:
                outcome["error"] = f"Timeout after {limit} seconds"
            finally:
                if proc.poll() is None:
                    os.killpg(proc.pid, signal.SIGTERM)
                    try:
                        proc.wait(18)
                    except subprocess.TimeoutExpired:
                        os.killpg(proc.pid, signal.SIGKILL)
    outcome["seconds"] = round(time.monotonic()-start, 1)
    (dest/"status.json").write_text(json.dumps(outcome, indent=2)+"\n")
    print(name, outcome["status"], outcome["seconds"], flush=True)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--checks", nargs="+", choices=[*OFFLINE, *GOALS, "soak", "campaign", "gate", "offline", "all"])
    p.add_argument("--live", action="store_true", help="enable the private Mistral route")
    p.add_argument("--audit", action="store_true", help="review all captured screens with Mistral")
    p.add_argument("--record", action="store_true")
    p.add_argument("--attempts", type=int, default=3)
    p.add_argument("--decisions", type=int)
    p.add_argument("--seconds", type=int)
    p.add_argument("--reference", help="compare to this local suite instead of the approved one")
    p.add_argument("--approve", help="use this reviewed local tour as the visual reference")
    p.add_argument("--review", help="only review an existing session")
    p.add_argument("--audit-limit", type=int, default=64)
    args = p.parse_args()
    os.chdir(ROOT)
    STORE.mkdir(parents=True, exist_ok=True)
    def existing(key):
        path = (STORE/key).resolve()
        if path.parent != STORE or not path.is_dir():
            p.error("Expected a session name under .local/playtests")
        return path
    approved = STORE/"approved"
    if args.approve and (args.review or args.live or args.reference or args.audit or args.checks):
        p.error("Approval is a separate operation")
    if args.approve:
        folder = existing(args.approve)
        from playtest_review import approve
        approve(folder, approved)
        print("Approved", folder)
        return 0
    campaign = "campaign" in (args.checks or [])
    if campaign:
        args.campaign_decisions = 60 if args.decisions is None else args.decisions
        args.campaign_seconds = 1800 if args.seconds is None else args.seconds
    if args.decisions is None:
        args.decisions = 14
    if args.seconds is None:
        args.seconds = 240
    if not (7 <= args.decisions <= 60 and 1 <= args.attempts <= 100 and
            15 <= args.seconds <= (3600 if campaign else 900) and 1 <= args.audit_limit <= 100):
        p.error("Use 7–60 decisions, 1–100 attempts, 15–900 seconds (3600 for campaigns) and 1–100 audit calls")
    if campaign:
        args.seconds = min(900, args.seconds)
    cases = []
    for group in args.checks or ["offline"]:
        for case in {"gate": GATE, "offline": OFFLINE, "all": [*OFFLINE, *GOALS, "soak"]}.get(group, [group]):
            if case == "soak":
                cases.extend(f"soak-{i:03}" for i in range(1, args.attempts+1))
            else:
                cases.append(case)
    cases = list(dict.fromkeys(cases))
    if not args.live and (args.audit or (not args.review and set(cases).intersection(GOALS))):
        p.error("Blind play or screenshot review requires --live")
    ref = args.reference or (approved.read_text().strip() if approved.exists() else None)
    reference = existing(ref) if ref else None
    if reference and args.checks and "gate" in args.checks and "tour" not in cases:
        cases.append("tour")
    if args.review:
        out = existing(args.review)
    else:
        stamp = version()
        if any((ROOT/".local/host"/(part+".version")).read_text().strip() != stamp for part in ("home","native")):
            p.error("Build the matching native game and Home first")
        out = STORE/datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
        out.mkdir(mode=0o700)
        print(out, flush=True)
        (out/"session.json").write_text(json.dumps(dict(build=stamp, cases=cases, options=vars(args),
            commit=subprocess.check_output(["git", "rev-parse", "HEAD"], text=True).strip()), indent=2)+"\n")
        for name in cases:
            try:
                run(name, out/name, args)
            except OSError as exc:
                (out/name/"status.json").write_text(json.dumps({"status":"incomplete","error":str(exc)}))
            except KeyboardInterrupt:
                break
    from playtest_review import summarize
    return summarize(out, reference, args.audit, args.audit_limit)


if __name__ == "__main__":
    sys.exit(main())
