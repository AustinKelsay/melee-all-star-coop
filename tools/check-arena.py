"""Compare both test clients' first Arena match. Never certify remote play here."""

from pathlib import Path
import re
import sys


def match(log, pattern):
    found = re.search(pattern, log)
    if not found:
        raise ValueError(f"Missing evidence for {pattern}")
    return found.groups()


def result(log):
    if re.search(r"DESYNC|CRASH:|game crash|[1-9]\d* mismatched", log):
        raise ValueError("Crash or synchronization error")
    setup, = match(log, r"Friends lobby setup match (arena:\S+ stage \d+ seed [A-F0-9]+ .*"
                        r"P1 human char \d+ team 0 P2 human char \d+ team 0 "
                        r"P3 cpu char 2 team 1 P4 cpu char 20 team 1)")
    match(log, r"checksums agree through frame \d+ \([1-9]\d* compared, 0 mismatched\)")
    game, winner = match(log, r"arena: my game (\w+) ended \(winner ((?:PROAI|ARENA)#\d+)\)")
    frames, = match(log, r"netplay summary: mode direct frames ([1-9]\d*) .* desyncs 0 result completed")
    match(log, r"arena: room rev .* games 1\b")
    return setup, game, winner, frames


if __name__ == "__main__":
    root = Path(sys.argv[1])
    try:
        logs = [(root / str(i) / "output").read_text(errors="replace") for i in range(2)]
        first, second = map(result, logs)
        if first != second:
            raise ValueError("Clients disagree on the match, winner or frame count")
    except (ValueError, OSError) as error:
        sys.exit(f"Local match unverified. {error}")
    _, game, winner, frames = first
    print(f"PASS local 2v2 only. Match {game}, {frames} frames, winner {winner}, zero desyncs.")
    for line in logs[0].splitlines():
        if "test plan: cpu" in line and "after 1 games" in line:
            print(line)
    print("Same-room opponent changes and remote play still require a separate test.")
