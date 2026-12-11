"""Read post-frame data from finalized Slippi recordings for our four-slot probe."""

import re
from struct import unpack_from
from typing import NamedTuple


class State(NamedTuple):
    character: int
    action: int
    x: float
    y: float
    facing: float
    damage: float
    stocks: int


def frames(data):
    marker = b"raw[$U#l"
    start = data.index(marker) + len(marker)
    size = int.from_bytes(data[start:start+4], "big")
    raw = memoryview(data)[start+4:start+4+size]
    if len(raw) != size or size < 5 or raw[0] != 0x35:
        raise ValueError("Missing or unfinished event stream")
    pos = 1 + raw[1]
    if pos > size or (pos - 2) % 3:
        raise ValueError("Invalid event-size table")
    sizes = dict(unpack_from(">BH", raw, i) for i in range(2, pos, 3))
    result = {}
    while pos < size:
        kind = raw[pos]
        end = pos + 1 + sizes.get(kind, -1)
        if end <= pos or end > size:
            raise ValueError("Unknown or truncated replay event")
        if kind == 0x38:
            if end - pos < 34:
                raise ValueError("Short post-frame event")
            frame, port, follower = unpack_from(">iBB", raw, pos + 1)
            if not follower:
                # Rollback can produce multiple versions of the same frame.
                result[frame, port] = State(*unpack_from(">BHffff7xB", raw, pos + 7))
        pos = end
    return result


def compare(left, right, expected):
    if left != right:
        raise ValueError("Clients recorded different player states or frame coverage")
    if not left:
        raise ValueError("No post-frame events")
    first = min(f for f, _ in left)
    for port, damage in enumerate(expected):
        state = left.get((first, port))
        if not state or state.damage != damage or state.stocks != 1:
            raise ValueError(f"Port {port + 1} expected one stock at {damage}%, saw {state}")


def final_states(recording):
    return [recording[max(f for f, p in recording if p == port), port] for port in range(4)]


def check(directory, scenario):
    if scenario not in {"fixture", "reverse", "mismatch", "save", "heal-a", "heal-b", "victory"}:
        raise ValueError("Unknown scenario")
    refusals = 0
    fixture = scenario in {"fixture", "reverse", "mismatch"}
    mismatch = scenario == "mismatch"
    count = 1 if mismatch else 2
    results = []
    recordings = []
    for peer in ("0", "1"):
        path = directory / peer
        log = (path / "output").read_text(errors="replace")
        if re.search(r"DESYNC|CRASH:|coop: interrupted|[1-9]\d* mismatched|cannot write", log):
            raise ValueError(f"Peer {peer} reported an error")
        setups = []
        for game, cpu in enumerate(((2, 20), (9, 7))):
            setup = (rf"setup match arena:ARENA#0:{game} stage \d+ seed [A-F0-9]+ .*P1 human char 2 team 0 "
                     rf"P2 human char 2 team 0 P3 cpu char {cpu[0]} team 1 P4 cpu char {cpu[1]} team 1")
            found = re.search(setup, log)
            if not found:
                raise ValueError(f"Missing team setup for Encounter {game + 1}")
            setups.append(found.group())
        summaries = re.findall(r"netplay summary: mode direct frames (\d+) .* desyncs 0 result completed", log)
        winners = re.findall(r"arena: my game (\w+) ended \(winner (\S+)\)", log)
        if len(summaries) != count or len(winners) != count or log.count("online: match starts,") != count:
            raise ValueError(f"Expected {count} completed matches on peer {peer}")
        if mismatch:
            # One client can drop the link before the other's settle timer fires.
            # Both must detect the disagreement and cancel. At least one must
            # explicitly reject the setup after the timer.
            if "MISMATCH, waiting" not in log or log.count("coop: setup cancelled before play") != 1:
                raise ValueError("Missing mismatch detection or cancellation")
            refusals += bool(re.search(r"setup hash: setup differs .*match not started", log))
        elif "coop: setup cancelled" in log or "MISMATCH, waiting" in log:
            raise ValueError("Unexpected setup disagreement")
        choices = re.findall(r"coop: next A (\d+) B (\d+) hearts (\d+)", log)
        if len(choices) != 1 or fixture != ("coop: synthetic first win" in log):
            raise ValueError("Unexpected Run transition")
        files = sorted(path.glob("Encounter-*.slp"))
        if len(files) != count:
            raise ValueError("Incomplete recordings")
        endings = re.findall(r"coop: (victory|defeat)", log)
        results.append((summaries, winners, choices, endings, setups))
        recordings.append([frames(p.read_bytes()) for p in files])
    if results[0] != results[1]:
        raise ValueError("Clients disagree on setup, results or healing")
    left, right = recordings
    cpu = 0 if fixture else 300
    compare(left[0], right[0], (0, 0, cpu, cpu))
    final = final_states(left[0])
    damage = [37, 81] if fixture else [int(s.damage) if s.stocks else 100 for s in final[:2]]
    if not fixture and (any(s.stocks for s in final[2:]) or not any(s.stocks for s in final[:2])):
        raise ValueError("Scripted team did not win the first fight")
    if scenario in ("heal-a", "heal-b"):
        damage[int(scenario == "heal-b")] = 0
    if tuple(map(int, results[0][2][0])) != (*damage, int(not scenario.startswith("heal-"))):
        raise ValueError("Rest does not agree with the final replay damage and choice")
    if mismatch:
        if results[0][3]:
            raise ValueError("Cancelled setup produced a campaign ending")
        if not refusals:
            raise ValueError("No explicit setup refusal on either peer")
        return "Both clients detected and stopped the mismatched second fight"
    if scenario == "reverse":
        damage.reverse()
    second_cpu = 300 if scenario == "victory" else 0
    compare(left[1], right[1], (*damage, second_cpu, second_cpu))
    last = final_states(left[1])
    human_alive = any(s.stocks for s in last[:2])
    cpu_alive = any(s.stocks for s in last[2:])
    outcome = "victory" if human_alive else "defeat"
    if human_alive == cpu_alive or results[0][3] != [outcome]:
        raise ValueError("Run ending disagrees with final stocks")
    if scenario == "victory" and not human_alive:
        raise ValueError("Scripted team did not win the second fight")
    return f"Two matches agree, second start {damage[0]}% / {damage[1]}%, {sum(map(len, left))} player frames, {outcome}"


if __name__ == "__main__":
    import sys
    from pathlib import Path

    try:
        print("PASS", check(Path(sys.argv[1]), sys.argv[2]))
    except (ValueError, OSError) as error:
        sys.exit(f"Local transition unverified. {error}")
