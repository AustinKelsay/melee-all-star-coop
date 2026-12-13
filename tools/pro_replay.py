"""Evidence for the isolated trained fighter rehearsals."""
import re

from arena_replay import compare_inputs, frames, session_log
from classic_opener import game_start
from full_classic import final_players


def opening_damage(root):
    # Native Practice has a fixed CPU opener. A sampled model plays it
    # differently each time. Derive carryover from the finished fight.
    if "pilots: game 1 " not in session_log(root / "0"):
        return (5, 8)
    data = (root / "0/Encounter-001.slp").read_bytes()
    return tuple(100 if value is None else value for value in final_players(frames(data)))


def verify_models(root, game, ports):
    """Check both actual recordings, including all model pads and their owners.

    ports maps zero-based port to (owner, fighter, policy basename).
    """
    samples = []
    for side in (0, 1):
        folder = root / str(side)
        log = session_log(folder)
        data = (folder / f"Encounter-{game:03}.slp").read_bytes()
        pads, ends = {}, {}
        states = frames(data, applied=pads, bookends=ends)
        samples.append((pads,ends,states))
        for port,(owner,fighter,model) in ports.items():
            seat = game_start(data) + 0x65 + 0x24*port
            if (data[seat],data[seat+1]) != (fighter,0):
                raise ValueError(f"Game {game} missing pad fighter {fighter} at P{port+1}")
            if owner == side:
                if (not re.search(fr"pro ai: P{port+1} plays pro \d+ with {model}_d18_",log)
                        or not re.search(fr"pro ai: {model}_d18_.*loaded in",log)
                        or re.search(fr"pro ai: P{port+1} answer for frame \d+ is late",log)):
                    raise ValueError(f"Missing or late P{port+1} policy on client {side}")
            movements = {pad for (_,p),pad in pads.items() if p==port}
            if len(movements)<4:
                raise ValueError(f"P{port+1} did not produce varied input in game {game}")
    a,b=samples
    if not a[2] or a[2]!=b[2]:
        raise ValueError("Model fight states disagree")
    compare_inputs(a[0],b[0],a[1],b[1])
    print(f"PASS game {game}, {len(ports)} trained fighters, {len(a[2])} matching states and confirmed pads")
