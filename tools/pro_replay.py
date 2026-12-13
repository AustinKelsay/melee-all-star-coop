"""Evidence for the isolated trained fighter rehearsals."""
import re

from arena_replay import compare_inputs, frames, session_log
from classic_opener import game_start
from full_classic import final_players


def opening_damage(root):
    # Native Practice has a fixed CPU opener. A sampled model plays it
    # differently each time. Derive carryover from the finished fight.
    if "pilots: game 1 " not in session_log(root / "0") and "partner: game 1 " not in session_log(root / "1"):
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
            # These are the same display names the game puts under the stocks.
            start = game_start(data)
            offset = start + 0x1a5 + 31*port
            title = data[offset:offset+31].split(b"\0", 1)[0]
            if title != f"P{port+1} Pro".encode():
                raise ValueError(f"Game {game} mislabels trained P{port+1} as {title!r}")
            seat = start + 0x65 + 0x24*port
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


def verify_partner_run(root, verify_pair):
    """Both full Solo fights must be played by P2. Only P1 can spend the Heart."""
    from records import read_events
    for i in (1,3):
        verify_models(root,i,{1:(1,20,"falco")})
    a,b=opening_damage(root)
    verify_pair(root,1,(0,0,0,0))
    verify_pair(root,2,(a,b),stocks=(1,1))
    verify_pair(root,3,(0,b,0,0))
    for side in ("0","1"):
        log=session_log(root/side)
        expected=[] if side=="0" else ["1","3"]
        if re.findall(r"partner: game (\d+) P2 ",log)!=expected or "pilots: game " in log:
            raise ValueError("Partner took a seat outside a Solo fight")
        with (root/side/"output").open("rb") as source:
            events=list(read_events(source))
        if [(f.game,f.fight,f.pro_partner) for f in events] != [(1,1,1),(2,2,1)]:
            raise ValueError("Solo results mixed models or counted Sanctuary")
    if (root/"career").exists():
        raise ValueError("Virtual session registered a real career")
    print("PASS Pro partner, P1 heal and undo, no model in Sanctuary, ordinary rivals and carryover",a,b)
