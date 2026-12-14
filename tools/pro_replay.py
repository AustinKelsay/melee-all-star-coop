"""Evidence for the isolated trained fighter rehearsals."""
import re

from arena_replay import compare_inputs, frames, session_log
from classic_opener import game_start
from full_classic import final_players


def plus_rivals(seed):
    """Two real seeded openers. Each policy plays on the other machine in the second."""
    pair = {112:((7,"luigi"),(19,"sheik")),1055:((19,"sheik"),(7,"luigi"))}[seed]
    return {i+2:(i,*fighter) for i,fighter in enumerate(pair)}


def native_rivals(seed):
    """Expected model owners in fight one and the rematch across the playable room."""
    if seed == 0:  # Regular four-model rehearsal, seed 33811.
        return {2: (0, 2, "fox"), 3: (1, 20, "falco")}, {}
    if seed == 544:
        return {}, plus_rivals(1055)
    if seed in (112, 1055):
        return plus_rivals(seed), {2: (0, 17, "yoshi")}
    raise ValueError("Unknown native model rehearsal")


def trained_path(choice, carry):
    """Independent replay expectations for the Adventure fork on seed 1092."""
    partner = {1: (1, 20, "falco")}
    if choice == "spring":
        healed = tuple(max(0, n - 20) for n in carry)
        return 0, (31, 17, 11, 1), healed, {**partner, 2: (0, 17, "yoshi")}
    if choice == "trial":
        return 1, (8, 7, 19, 2), carry, {**partner, 2: (0, 7, "luigi"), 3: (1, 19, "sheik")}
    raise ValueError("Use spring or trial for the trained Adventure fork")


def opening_damage(root):
    # Only the ordinary 33811 fixture has fixed results. Other CPU openers
    # and sampled models use the damage in their own completed replay.
    log = session_log(root / "0")
    if ("classic: seed 33811 game 1 " in log and "pilots: game 1 " not in log
            and "partner: game 1 " not in session_log(root / "1")):
        return (5, 8)
    data = (root / "0/Encounter-001.slp").read_bytes()
    return tuple(100 if value is None else value for value in final_players(frames(data)))


def check_undo(room, opening):
    """Check the P1 heal, withdrawal and re-acceptance on a single client."""
    parts = room.split("sanctuary: votes 1 1 ")
    if len(parts)!=3 or parts[1].count("sanctuary: votes 0 1 ")!=1:
        raise ValueError("Expected two agreements with one P1 withdrawal in between")
    if not opening:
        # A perfect opener has no damage animation or change to report.
        if re.search(r"sanctuary: HUD P1 [1-9]",room):
            raise ValueError("A full-health P1 took damage on undo")
        return
    before, accepted, again = parts
    healed, restored = accepted.split("sanctuary: votes 0 1 ")
    zero = "sanctuary: HUD P1 0\n"
    if zero in before:
        raise ValueError("Proposal changed the HUD before both players agreed")
    if zero not in healed or zero not in again or f"sanctuary: HUD P1 {opening}\n" not in restored:
        raise ValueError(f"Expected heal, undo to {opening}% and heal again")


def idle_frames(states, port):
    """Count the standing Wait action and longest stretch, excluding the countdown and KOs."""
    waiting = active = longest = streak = 0
    last = -1
    for frame,seat in sorted(states):
        state = states[frame,seat]
        if seat!=port or frame<0 or not state.stocks:
            continue
        active += 1
        if state.action==14:
            waiting += 1
            streak = streak+1 if frame==last+1 else 1
            last = frame
            longest = max(longest,streak)
    return waiting,active,longest


def check_forms(states, port, model):
    """Use the internal character in every post-frame event, including transformations."""
    expected = {"fox":1,"falco":22,"marth":18,"yoshi":14,"luigi":17,"sheik":7}[model]
    count = longest = current = 0
    for (frame,p), state in sorted(states.items()):
        if p!=port or not state.stocks:
            continue
        if state.character==expected:
            count += 1
            current = 0
        elif model=="sheik" and state.character==19:
            current += 1
            longest = max(current,longest)
        else:
            raise ValueError(f"Unexpected fighter at frame {frame} for P{port+1} {model}")
    if not count or longest>240:
        raise ValueError(f"Missing or stuck P{port+1} {model}, {longest} frames transformed")
    return longest


def rival_targets(states, port, starts):
    """Retain the initial start and retargets, excluding a return to Sheik.

    A rival samples the previous post-frame. A new form requires a fresh
    policy, even when the target stayed the same. Require both post-frames
    on the same port so that gaps cannot mask a missing decision.
    """
    result = starts[:1]
    for start in starts[1:]:
        before, after = states.get((start-1,port)), states.get((start,port))
        if before and after and (before.character, after.character)==(19,7):
            continue
        result.append(start)
    return result


def inactive_frames(states, pads, bookends, port):
    """A one-stock port can disappear while the other fighters keep playing."""
    last=max((f for f,p in states if p==port),default=-1)
    if (last<0 or states[last,port].stocks!=0 or
            max((f for f,p in pads if p==port),default=-1)!=last):
        return range(0)
    # A missing frame or truncated stream is insufficient evidence of a KO.
    if (any((f,port) not in states or (f,port) not in pads for f in range(last+1))
            or states[0,port].stocks!=1):
        return range(0)
    end=max(f for f,_ in states)
    return range(last+1,min(end,bookends.get(end,-1))+1)


def check_switches(log, port, starts, *, inactive=range(0)):
    """Check continuous decisions only while the one-stock opener can use them."""
    if not starts or (inactive and starts[0]>=inactive.start):
        raise ValueError(f"P{port+1} had no model start before elimination")
    kept = re.findall(rf"pro ai: P{port+1} keeping queued inputs at frame (\d+)",log)
    observed = [f for f in map(int,kept) if f not in inactive]
    expected = [f for f in starts[1:] if f not in inactive]
    if observed!=expected:
        raise ValueError(f"P{port+1} queued inputs disagree with {len(expected)} continuous "
                         f"restarts (first five expected {expected[:5]}, kept {observed[:5]})")


def retarget_inputs(pads, port, starts):
    """Local rivals sample after the frame and the test room adds two frames of pad delay."""
    active = windows = 0
    for start in starts[1:]:
        inputs = [pads.get((start+offset, port)) for offset in range(3,21)]
        if start<18 or None in inputs:
            continue
        windows += 1
        active += any(abs(value)>.05 for pad in inputs for value in pad)
    return active,windows


def verify_models(root, game, ports, *, reaction=18, local_attacks=False):
    """Check both actual recordings, including all model pads and their owners.

    ports maps zero-based port to (owner, fighter, policy basename).
    """
    samples = []
    for side in (0, 1):
        folder = root / str(side)
        log = session_log(folder)
        # The Windows guest keeps campaign messages in a separate log. Use
        # recording markers from the same stream as the per-seat policy logs.
        marker = "replay: recording online game "
        current = log.partition(f"{marker}{game}\n")[2].partition(marker)[0]
        if re.search(r"pro ai: (?:step|input|output):|pro ai: no policy for",current):
            raise ValueError(f"Uncontrolled fighter or inference error on client {side}, game {game}")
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
                starts = re.findall(fr"pro ai: P{port+1} plays pro \d+ with (.+)",current)
                if (not starts or not re.search(fr"pro ai: {model}_d18_.*loaded in",log)
                        or re.search(fr"pro ai: P{port+1} answer for frame \d+ is late",current)):
                    raise ValueError(f"Missing or late P{port+1} policy on client {side}, game {game}")
                expected = 18 if port==1 else reaction
                timing = "opponent frames" if expected>18 else "added"
                if any(not line.startswith(f"{model}_d18_") or
                       f"18 frames of delay + {expected-18} {timing}," not in line for line in starts):
                    raise ValueError(f"P{port+1} model or reaction differs from {model} {expected}f in game {game}")
                if port>=2:
                    changes = [int(re.search(r"from frame (\d+)",line)[1]) for line in starts]
                    changes = rival_targets(states,port,changes)
                    # Always check both rivals in the one-stock opener,
                    # including the packaged guest under time correction.
                    if game==1 and set(ports)>={2,3}:
                        after_ko=inactive_frames(states,pads,ends,port)
                        check_switches(current,port,changes,inactive=after_ko)
                    if local_attacks:
                        active,windows = retarget_inputs(pads,port,changes)
                        print(f"P{port+1} inputs during {active}/{windows} complete restart windows")
            movements = {pad for (_,p),pad in pads.items() if p==port}
            if len(movements)<4:
                raise ValueError(f"P{port+1} did not produce varied input in game {game}")
    a,b=samples
    if not a[2] or a[2]!=b[2]:
        raise ValueError("Model fight states disagree")
    compare_inputs(a[0],b[0],a[1],b[1])
    # A sampled model can legitimately hold position. Report long idle periods
    # for playtest review separately from deterministic input agreement.
    for port,(_,_,model) in ports.items():
        changed = check_forms(a[2],port,model)
        if changed:
            print(f"P{port+1} Sheik spent at most {changed} consecutive frames as Zelda")
        waiting,active,longest = idle_frames(a[2],port)
        if not active:
            raise ValueError(f"Game {game} has no active P{port+1} frames")
        print(f"P{port+1} {model} {18 if port==1 else reaction}f, Wait {waiting}/{active} ({waiting/active:.1%}), longest {longest}f")
    print(f"PASS game {game}, {len(ports)} trained fighter{'s' if len(ports)!=1 else ''}, {len(a[2])} matching states and confirmed pads")


def check_trained_fight(root, scene, fight):
    """Frozen First route. The trained rival goes before an engine CPU in the game block."""
    ports = {1:(1,20,"falco")}
    if fight==1:
        ports.update({2:(0,2,"fox"),3:(1,20,"falco")})
    if fight==6:
        ports[2]=(0,17,"yoshi")
    if fight==7:
        ports[2]=(0,9,"marth")
    check_trained_seats(root,scene,ports,22 if fight==1 else 20)


def check_trained_seats(root,scene,ports,reaction,*,local_attacks=True):
    for side in ("0","1"):
        data=(root/side/f"Encounter-{scene:03}.slp").read_bytes()
        first=game_start(data)+0x65
        for p in (2,3):
            if data[first+0x24*p+1]!=int(p not in ports):
                raise ValueError(f"Wrong rival controller on seat {side} in scene {scene}")
    verify_models(root,scene,ports,reaction=reaction,local_attacks=local_attacks)


def check_trained_records(root,attempts):
    """Virtual Runs emit normal result lines, without writing to the player's career."""
    from records import read_events
    scenes = [str(game+row[0]-1) for game,row in enumerate(attempts,1)]
    rivals = [scene for scene,row in zip(scenes,attempts) if row[0] in (1,6,7)]
    if (root/"career").exists():
        raise ValueError("The rehearsal registered career credit")
    for side in ("0","1"):
        log=session_log(root/side)
        if (re.findall(r"^partner: game (\d+) P2 ",log,re.M)!=(scenes if side=="1" else [])
                or re.findall(r"^pilots: game (\d+) ",log,re.M)!=rivals):
            raise ValueError(f"Wrong model in a fight or Sanctuary on seat {side}")
        with (root/side/"output").open("rb") as source:
            events=list(read_events(source))
        previous=None
        for row,result in zip(attempts,events,strict=True):
            if (result.fight!=row[0] or not result.pro_partner or result.ai!=4
                    or not result.follows(previous)):
                raise ValueError(f"Incorrect trained Run event on seat {side}, fight {row[0]}")
            previous=result
        if not previous or not previous.victory:
            raise ValueError("Expected a complete trained Run")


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
