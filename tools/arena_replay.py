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


def frames(data, controls=None, *, horizontal=None, attackers=None, bookends=None, applied=None, items=None):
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
        if kind == 0x3B and items is not None:
            if end - pos < 28:
                raise ValueError("Short item update")
            frame, item = unpack_from(">iH", raw, pos + 1)
            x, y = unpack_from(">ff", raw, pos + 20)
            items.append((frame, item, x, y))
        if kind == 0x37 and (controls is not None or horizontal is not None or applied is not None):
            if end - pos < 41:
                raise ValueError("Short pre-frame event")
            frame, port, follower = unpack_from(">iBB", raw, pos + 1)
            # Countdown can still contain local menu inputs on frame -123.
            # Compare applied controls from frame zero, and all post-frame states.
            if not follower and frame >= 0 and applied is not None:
                if end - pos < 49:
                    raise ValueError("Missing applied controller state")
                applied[frame, port] = unpack_from(">5fI", raw, pos + 25)
            if not follower and port < 2 and frame >= 0:
                if controls is not None:
                    controls[frame, port] = unpack_from(">f", raw, pos + 37)[0]
                if horizontal is not None:
                    horizontal[frame, port] = unpack_from(">f", raw, pos + 25)[0]
        if kind == 0x3c and bookends is not None:
            if end-pos < 9:
                raise ValueError("Short frame bookend")
            frame, finalized = unpack_from(">ii", raw, pos+1)
            bookends[frame] = finalized
        if kind == 0x38:
            if end - pos < 34:
                raise ValueError("Short post-frame event")
            frame, port, follower = unpack_from(">iBB", raw, pos + 1)
            if not follower:
                # Rollback can produce multiple versions of the same frame.
                if attackers is not None:
                    attackers[frame, port] = raw[pos + 32]
                result[frame, port] = State(*unpack_from(">BHffff7xB", raw, pos + 7))
        pos = end
    return result


def compare(left, right, expected, stocks=(1, 1, 1, 1)):
    if left != right:
        raise ValueError("Clients recorded different player states or frame coverage")
    if not left:
        raise ValueError("No post-frame events")
    first = min(f for f, _ in left)
    for port, damage in enumerate(expected):
        state = left.get((first, port))
        if not state or state.damage != damage or state.stocks != stocks[port]:
            raise ValueError(f"Port {port + 1} expected {stocks[port]} stocks at {damage}%, saw {state}")


def compare_inputs(left, right, a, b):
    if left == right:
        return
    # A recording may close at the KO before a predicted pad is rewritten.
    # Only exempt the explicit unfinalized suffix of one rollback window.
    # Frame coverage and every resulting post-frame state still have to match.
    last = max((f for f, _ in left), default=-1)
    if (left.keys() != right.keys() or max(a, default=-1) != last or max(b, default=-1) != last
            or not all(last-7 <= marks[last] <= last for marks in (a,b))):
        raise ValueError("Different input coverage or missing finalization evidence")
    stable = min(a[last], b[last])
    if any(left[key] != right[key] for key in left if key[0] <= stable):
        raise ValueError("Clients disagree on confirmed inputs")


def final_states(recording):
    return [recording[max(f for f, p in recording if p == port), port] for port in range(4)]


def check_controls(states, controls, swapped):
    # The scripted holds last five or eight frames. Stalls can stretch a
    # pulse, so check the median duration over five loops in each direction.
    # Replay fighter IDs differ from the menu IDs.
    first = min(f for f, _ in states)
    for player, (fighter, length) in enumerate(((1, 5), (22, 8))):
        port = player ^ swapped
        state = states.get((first, port))
        if not state or state.character != fighter:
            raise ValueError(f"Player {player} lost their fighter")
        for start, direction in ((24, -1), (36, 1)):
            widths = []
            for tick in range(start, start + 120, 24):
                pulse = [controls.get((f, port)) for f in range(tick, tick + 12)]
                if None in pulse:
                    raise ValueError("Missing player input")
                widths.append(pulse.count(direction))
            if sorted(widths)[2] != length:
                raise ValueError(f"Wrong control pattern for player {player}")


def session_log(path):
    """Read both streams for checks that do not rely on inter-stream ordering."""
    output = (path / "output").read_text(errors="replace")
    campaign = path / "campaign.log"
    if campaign.is_file():
        output += "\n" + campaign.read_text(errors="replace")
    return output


def verify_confirmations(root, games, rooms=()):
    expected = [("sanctuary: confirmed scene" if i in rooms else "coop: confirmed game", str(i))
                for i in range(1, games+1)]
    for seat in ("0", "1"):
        log = session_log(root / seat)
        events = re.findall(r"(coop: confirmed game|sanctuary: confirmed scene) (\d+) with peer", log)
        if events != expected:
            raise ValueError(f"Missing, duplicate or out-of-order confirmation on seat {seat}")
        # Arena receives Game End directly from the replay stream. Checking
        # the order catches an early close even if every prediction was right.
        engine = (root / seat / "port.log").read_text(errors="replace")
        events = re.findall(r"^(coop: stable report|arena: my game [0-9A-F]+ ended)", engine, re.M)
        if [e.startswith("coop:") for e in events] != [True, False] * games:
            raise ValueError(f"Expected one replay ending after each stable report on seat {seat}")


def check_peer(log, player, swapped, silent):
    port = player ^ swapped
    games = 1 if silent else 2
    if re.findall(r"online: match starts, local port (\d+)", log) != [str(port)] * games:
        raise ValueError("Wrong local controller port")
    if re.findall(r"coop: own bot (\d+)", log) != [str((9, 7)[port])]:
        raise ValueError("Missing own CPU edit")
    remote = "the host" if port else "a member"
    if log.count(f"arena: link to {remote} up") != 1:
        raise ValueError("Missing or repeated room connection")
    votes = [["1 0 0"], []] if silent else [["1 0 0", "2 0 1"], ["1 1 1", "2 1 1"]]
    for action, who in (("sent", player), ("received", 1-player)):
        actual = re.findall(rf"coop: {action} ballot (\d+) player (\d+) choice (\d+)", log)
        if [" ".join(v) for v in actual] != votes[who]:
            raise ValueError(f"Incorrect {action} votes on player {player}")
    if silent:
        if ("coop: still waiting ballot 1 hearts 1" not in log or "coop: split vote" in log
                or "setup match arena:ARENA#0:1" in log):
            raise ValueError("Missing vote did not hold Rest")
    elif log.count("coop: split vote hearts 1") != 1:
        raise ValueError("Disagreement must preserve the Heart")


def check(directory, scenario):
    duo = scenario in {"duo", "swap", "silent", "drop"}
    swapped = scenario == "swap"
    silent = scenario in {"silent", "drop"}
    if not duo and scenario not in {"fixture", "reverse", "mismatch", "save", "heal-a", "heal-b", "victory"}:
        raise ValueError("Unknown scenario")
    refusals = 0
    fixture = scenario in {"fixture", "reverse", "mismatch"}
    mismatch = scenario == "mismatch"
    count = 1 if mismatch or silent else 2
    results = []
    recordings = []
    inputs, marks = [], []
    fighters = (20, 2) if swapped else (2, 20) if duo else (2, 2)
    for peer in ("0", "1"):
        path = directory / peer
        log = session_log(path)
        if re.search(r"DESYNC|CRASH:|coop: interrupted|[1-9]\d* mismatched|cannot write", log):
            raise ValueError(f"Peer {peer} reported an error")
        if duo:
            check_peer(log, int(peer), swapped, silent)
            if scenario == "drop" and peer == "0":
                # Arena events are buffered independently of the campaign log.
                if ("link to a member lost" not in log or not re.search(
                        r"still waiting ballot 1 hearts 1.*coop: peer left at Rest, interrupted, hearts 1",
                        log, re.S)):
                    raise ValueError("Host did not stop on guest departure")
        setups = []
        for game, cpu in enumerate(((2, 20), (9, 7))):
            if game and silent:
                break
            setup = (rf"setup match arena:ARENA#0:{game} stage \d+ seed [A-F0-9]+ .*P1 human char {fighters[0]} team 0 "
                     rf"P2 human char {fighters[1]} team 0 P3 cpu char {cpu[0]} team 1 P4 cpu char {cpu[1]} team 1")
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
        if len(choices) != int(not silent) or fixture != ("coop: synthetic first win" in log):
            raise ValueError("Unexpected Run transition")
        files = sorted(path.glob("Encounter-*.slp"))
        if len(files) != count:
            raise ValueError("Incomplete recordings")
        endings = re.findall(r"coop: (victory|defeat)", log)
        results.append((summaries, winners, choices, endings, setups))
        inputs.append([{} for _ in files])
        marks.append([{} for _ in files])
        recordings.append([frames(p.read_bytes(), c if duo else None, bookends=m)
                           for p, c, m in zip(files, inputs[-1], marks[-1])])
        if duo:
            for states, controls in zip(recordings[-1], inputs[-1]):
                check_controls(states, controls, swapped)
    for args in zip(*inputs, *marks):
        compare_inputs(*args)
    if results[0] != results[1]:
        raise ValueError("Clients disagree on setup, results or healing")
    left, right = recordings
    cpu = 0 if fixture else 300
    compare(left[0], right[0], (0, 0, cpu, cpu))
    final = final_states(left[0])
    damage = [37, 81] if fixture else [int(s.damage) if s.stocks else 100 for s in final[:2]]
    if not fixture and (any(s.stocks for s in final[2:]) or not any(s.stocks for s in final[:2])):
        raise ValueError("Scripted team did not win the first fight")
    if silent:
        if results[0][3]:
            raise ValueError("Missing vote produced a campaign ending")
        if scenario == "drop":
            return "Guest exited during Rest, host interrupted the Run without spending the Heart"
        return "Both players stayed at Rest with one Heart and no second match"
    if swapped:
        damage.reverse()  # Translate port order to A, B before applying the vote.
    if duo or scenario in ("heal-a", "heal-b"):
        damage[int(scenario == "heal-b")] = 0
    if tuple(map(int, results[0][2][0])) != (*damage, int(not duo and not scenario.startswith("heal-"))):
        raise ValueError("Rest does not agree with the final replay damage and choice")
    if mismatch:
        if results[0][3]:
            raise ValueError("Cancelled setup produced a campaign ending")
        if not refusals:
            raise ValueError("No explicit setup refusal on either peer")
        return "Both clients detected and stopped the mismatched second fight"
    if scenario == "reverse" or swapped:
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
        from arena_network import verify
        directory = Path(sys.argv[1])
        profile = sys.argv[3] if len(sys.argv) > 3 else "local"
        if profile == "local" and (directory / "before.json").exists():
            raise ValueError("Specify the simulated network profile to verify this test")
        result = check(directory, sys.argv[2])
        if profile != "local":
            result += ". " + verify(directory, profile)
        print("PASS", result)
    except (ValueError, OSError) as error:
        sys.exit(f"Local transition unverified. {error}")
