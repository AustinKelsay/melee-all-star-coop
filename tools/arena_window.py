"""Drive a real local window on a disposable X server and compare its replays."""
import argparse
import os
from pathlib import Path
import re
import signal
import subprocess
import time

from Xlib import X, XK, display, protocol
from Xlib.ext import xtest
from Xlib.error import BadWindow

from arena_replay import check, compare, compare_inputs, frames, session_log, verify_confirmations
from classic_opener import game_start, setup as replay_setup
from full_classic import RUNS, captain_practice
from pro_replay import (check_trained_seats, check_undo, native_rivals, opening_damage,
                        plus_rivals, verify_models, verify_partner_run)


def local_plus():
    from native.pro_ai import ready
    return ready("7-easy-33811",optional=True)==2


def verify_pair(root, game, expected, stocks=(1, 1, 1, 1)):
    samples = []
    for seat in ("0", "1"):
        data = (root / seat / f"Encounter-{game:03}.slp").read_bytes()
        horizontal, vertical, marks = {}, {}, {}
        states = frames(data, vertical, horizontal=horizontal, bookends=marks)
        samples.append((states, horizontal, vertical, marks))
    compare(samples[0][0], samples[1][0], expected, stocks)
    for axis in (1,2):
        compare_inputs(samples[0][axis], samples[1][axis], samples[0][3], samples[1][3])
    return samples[0][1]


def verify_selection(root, mode, team, picks=None, game=1):
    """Read the actual costumes assigned by Teams from each Slippi game start."""
    fighters = picks or {"solo": [2, 20], "setup": [3, 19]}.get(mode, [2, 21])
    enemy = 0 if team == 1 else 1
    # The same team color can map to different costume indices per fighter.
    costumes = {(2, 20, 1): [2, 2], (2, 21, 2): [3, 0], (22, 7, 2): [3, 0], (22, 19, 2): [3, 3]}.get((*fighters, team))
    for seat in ("0", "1"):
        data = (root / seat / f"Encounter-{game:03}.slp").read_bytes()
        first = game_start(data) + 0x65
        slots = [first + i * 0x24 for i in range(4)]
        chosen = [data[p] for p in slots[:2]]
        outfits = [data[p+3] for p in slots[:2]]
        teams = [data[p+9] for p in slots]
        if chosen != fighters or teams != [team, team, enemy, enemy]:
            raise ValueError(f"Unexpected replay fighters {chosen} or teams {teams} on seat {seat}")
        if costumes is None:
            costumes = outfits
        if outfits != costumes:
            raise ValueError(f"Unexpected costumes {outfits} on seat {seat}")
    print(f"PASS both replays match fighters {fighters} and team {team}, costumes {outfits}")


def verify_matchup(root, solo, coin=None, captain=None):
    """Two manual matches at the same fight, with no campaign progression."""
    if (root / "career").exists():
        raise ValueError("Single fight registered a career")
    stage, rivals, level = (32, {9, 12}, 6) if solo else (31, {0, 25}, 7)
    number = "7/7" if solo else "10/13"
    seed = captain.seed if captain else 33811
    goal = None if solo else "Full Credit"
    if captain:
        number, stage, rivals, level = "3/7", 31, set(captain.rivals), captain.level
        goal = captain.goal
    pro = os.getenv("COOP_TEST_PRO")=="1"
    partner = solo and os.getenv("COOP_TEST_PARTNER")=="1"
    opener = pro and (partner or not solo)
    plus = int(os.getenv("COOP_TEST_PLUS","0"))
    if opener:
        number, stage, rivals, level = "1/7", 28, {2, 20}, 1
        goal = "Stand Together"
    if plus:
        goal = "Guard P2" if plus==112 else None
        seed, stage, rivals = plus, 31 if plus==112 else 8, {7,19}
    stocks = {}
    for side in ("0", "1"):
        log = session_log(root / side)
        if (any(token in log for token in ("record: v", "sanctuary: visit", "trophies: first", "Clean Sweep enabled"))
                or log.count("desyncs 0 result completed") != 2 or log.count("play: retry after game 1") != 1
                or log.count("20XX CPUs "+("off" if solo and not captain and not pro else "on")) < 2):
            raise ValueError("Unexpected practice progression, retry or AI on seat "+side)
        for i in (1, 2):
            if f"classic: seed {seed} game {i} fight {number} " not in log:
                raise ValueError("Changed route or fight")
            if goal and f"challenge: game {i} {goal} " not in log:
                raise ValueError("Missing practice challenge")
            if (captain or plus) and not goal and f"challenge: game {i} " in log:
                raise ValueError("Unexpected goal in practice")
            data = (root / side / f"Encounter-{i:03}.slp").read_bytes()
            arena, a, b, left, right = replay_setup(data)
            pos = game_start(data)
            if captain:
                x, y = captain.stocks(a,b)
                if f"captain: game {i} leader {captain.rivals[0]} stocks {x} {y}" not in log:
                    raise ValueError("Extra stock assigned to the wrong rival")
                stocks[i] = (1, 1, x, y)
            if pro:
                slots = [pos + 0x65 + 0x24*j for j in (2,3)]
                if [data[p+1] for p in slots] != [0, int(not opener)]:
                    raise ValueError("Expected trained opponents before ordinary CPU slots")
            if coin is not None:
                first = pos + 0x65
                players = [(data[p], data[p+1], data[p+9]) for p in (first, first+0x24)]
                if players != [(coin, 0, 1), (19, 1, 1)] or data[first+0x24+15] != 7:
                    raise ValueError(f"Native choice or partner changed on {side}: {players}")
            if (arena != stage or {a, b} != rivals or (left, right) != (level, level)
                    or data[pos+0x66] != 0 or data[pos+0x66+0x24] != int(solo and not partner)
                    or data[pos+0x10] != (1 if solo and not captain and not opener else 255)):
                raise ValueError("Incorrect stage, fighters, CPU levels, player slots or items")
    for i in (1, 2):
        ports = {}
        if pro:
            ports = {2:(0,2,"fox"),3:(1,20,"falco")} if opener else {2:(0,9,"marth")}
        if plus:
            ports = plus_rivals(plus)
        if partner:
            if plus:
                ports[1] = (1,19,"sheik") if os.getenv("SELECT")=="doubles" else (1,7,"luigi")
            else:
                ports[1] = (1,17,"yoshi") if os.getenv("SELECT")=="doubles" else (1,20,"falco")
        if ports:
            reaction = (22 if opener else 20) if os.getenv("COOP_TEST_ADAPTIVE")=="1" else 18
            verify_models(root,i,ports,reaction=reaction,
                          local_attacks=os.getenv("COOP_TEST_BATTLE_INPUTS")=="1")
        inputs = verify_pair(root, i, (0, 0, 0, 0), stocks.get(i, (1, 1, 2, 2) if solo and not opener else (1, 1, 1, 1)))
        if os.getenv("COOP_TEST_BATTLE_INPUTS")=="1":
            from journey_window import player_frames
            player_frames((root/"0"/f"Encounter-{i:03}.slp").read_bytes(),inputs,solo)
            print(f"PASS inward movement and C-stick attacks on attempt {i}")
        elif not any(p==0 and x<-.5 for (_,p),x in inputs.items()) or (
                not solo and not any(p==1 and x>.5 for (_,p),x in inputs.items())):
            raise ValueError("Missing manual movement on attempt "+str(i))


def verify_room_sounds(log, solo, split, heal_undo):
    # Only the displayed seat draws the Heart prompts. The stage signals
    # departure on both seats, including the hidden local partner.
    offer, heal, undo, depart = 1, 2, 3, 4
    expected = [offer] if split else []
    expected += [heal, undo, heal] if solo else [offer, undo, offer, heal]
    if heal_undo and not solo:
        expected += [undo, heal]
    expected.append(depart)
    actual = [int(cue) for cue in re.findall(r"sanctuary sound (\d+)", log)]
    if actual != expected:
        raise ValueError(f"Expected Sanctuary sounds {expected}, got {actual}")


def verify_portal(root, solo, split=False):
    final_visit = 2 if split else 1
    combat = final_visit + 2
    stops = []
    for seat in ("0","1"):
        base = root / seat
        log = session_log(base)
        if os.getenv("COOP_TEST_OBJECTS") == "1":
            # The practice opener clears two different rivals. Both the visible
            # game and the second simulation must create the two native items.
            stage = re.findall(r"Sanctuary engine: Heart mask (\d+), (\d+) trophies", log)
            if stage != [("3", "2")]*final_visit or "Sanctuary trophy " in log:
                raise ValueError(f"Unexpected native Sanctuary objects on seat {seat}: {stage}")
            # Check the actual item events independently of the spawn log.
            # 8 is the engine's Heart Container kind. Votes must not add
            # extra containers or carry a station into the following fight.
            for number in range(1, combat+1):
                items = []
                frames((base / f"Encounter-{number:03}.slp").read_bytes(), items=items)
                seen = {(x,y) for _, kind, x, y in items if kind == 8}
                expected = {(-66,32), (-18,32)} if 1 < number < combat else set()
                if seen != expected:
                    raise ValueError(f"Heart items on seat {seat} in scene {number}: {seen}")
        if os.getenv("COOP_STAGE_OBJECTS") == "0" and not os.getenv("COOP_WINE_TEST"):
            if "Sanctuary engine:" in log:
                raise ValueError("Stock rehearsal loaded the custom engine")
        if seat == "0" and os.getenv("COOP_TEST_AUDIO") == "1":
            verify_room_sounds(log, solo, split, os.getenv("COOP_TEST_HEAL_UNDO") == "1")
        if (log.count(f"sanctuary: portal visit {final_visit}, next fight 2") != 1 or
                "end 6, lras -1, stage 85" not in log or "score: game 2 " in log or
                "coop: game 2 " in log or "goal: game 2 " in log or "record: v" in log):
            raise ValueError("Portal counted as combat or missing on seat "+seat)
        visit = re.search(r"sanctuary: visit 1 before fight 2 hearts (\d+)",log)
        carry = re.search(r"coop: next A 0 B (\d+) hearts (\d+)",log)
        if not visit or not carry or int(visit[1]) != int(carry[2])+1:
            raise ValueError("Expected one P1 heal at the portal")
        if os.getenv("COOP_TEST_BOSS")=="1" and "finale Boss Duo" not in log:
            raise ValueError("Missing Boss Duo selection on seat "+seat)
        if deck:=os.getenv("COOP_TEST_DOUBLES"):
            from full_classic import verify_first_goal
            attackers={}
            battle=frames((base/"Encounter-001.slp").read_bytes(),attackers=attackers)
            goal="Split KOs" if deck=="split" else "One-Two"
            hearts=verify_first_goal(log,goal,battle,attackers)
            if "goals Doubles " not in log or int(visit[1])!=hearts or (deck=="split" and hearts!=3):
                raise ValueError("Doubles result differs from replay on seat "+seat)
        if "goals Teamwork " in log:
            from full_classic import final_players
            battle = frames((base/"Encounter-001.slp").read_bytes())
            elapsed = max(battle)[0]+133
            earned = None not in final_players(battle) and 0 < elapsed <= 3600
            receipt = f"goal: game 1 frames {elapsed} progress {int(earned)}/1 "
            verdict = "earned" if earned else "missed"
            hearts = 3+int(earned)
            payout = f"challenge: game 1 Fast Friends {verdict} hearts {hearts} total {int(earned)}"
            if log.count(receipt)!=1 or log.count(payout)!=1 or int(visit[1])!=hearts:
                raise ValueError("Teamwork result differs from replay on seat "+seat)
        if split:
            if ("sanctuary: split ballot 2 hearts 4" not in log or
                    "sanctuary: visit 2 before fight 2 hearts 4" not in log or
                    "score: game 3 " in log or log.count("end 6, lras -1, stage 85") != 2):
                raise ValueError("Split spent a Heart or left Rest")
            retry = frames((base/"Encounter-003.slp").read_bytes())
            if [retry[min(retry)[0],i].damage for i in (0,1)] != [5,8]:
                raise ValueError("Split applied a heal")
        room = (base / f"Encounter-{combat-1:03}.slp").read_bytes()
        guide_check = os.getenv("COOP_TEST_COUCH_GUIDE")=="1"
        cstick = {} if guide_check else None
        data = frames(room,cstick)
        last_room = log.rsplit("sanctuary: movement ready",1)[-1]
        pickup = re.search(r"sanctuary: votes 1 [01] frame (\d+)",last_room)
        if not pickup:
            raise ValueError("Missing first Heart pickup")
        if guide_check:
            # This fixture only opens the guide before the first pickup.
            # Both fighters should remain idle until it closes and A is tapped.
            limit=int(pickup[1])
            if limit<60 or "sanctuary: votes " in last_room[:pickup.start()]:
                raise ValueError("Unexpected vote during the couch guide check")
            for port in (0,1):
                actions={data[f,port].action for f in range(limit)}
                if actions!={14} or any(cstick[f,port] for f in range(limit)):
                    raise ValueError(f"Guide leaked into P{port+1} on seat {seat}: actions {actions}")
        grabbed = data[int(pickup[1]),0]
        if os.getenv("COOP_TEST_AIR_PICKUP")=="1":
            if grabbed.y<=5 or grabbed.action not in range(25,36):
                raise ValueError(f"Expected a jumping pickup without an aerial attack, got {grabbed}")
        elif os.getenv("COOP_TEST_CROUCH_PICKUP")=="1":
            frame=int(pickup[1])
            if any(data[f,0].action not in (39,40) for f in range(frame,frame+25)):
                raise ValueError("Expected a pickup during a sustained crouch")
            if frame>=23 and all(data[f,0].action in (39,40) for f in range(frame-23,frame)):
                raise ValueError("Crouch alone selected the Heart before A")
            cancel = re.search(r"sanctuary: votes 0 0 frame (\d+)",last_room)
            if not cancel or int(cancel[1])<=frame+24:
                raise ValueError("Held crouch cancelled the pickup")
        elif grabbed.action!=14:
            raise ValueError("Picking up a Heart should not jab")
        undo = re.search(r"sanctuary: votes 0 0 frame (\d+)",last_room)
        if not undo or any(data[f,0].action!=14 for f in range(int(undo[1]),int(undo[1])+8)):
            raise ValueError("Undo should not start a special move")
        opening = int(data[0,0].damage)
        accepted = last_room.rsplit("sanctuary: votes 1 1 ",1)[-1]
        if opening and "sanctuary: HUD P1 0\n" not in accepted:
            raise ValueError("Native HUD did not show the agreed heal on seat "+seat)
        if solo and opening:
            restored = last_room.split("sanctuary: votes 0 0 ",1)[1].split("sanctuary: votes",1)[0]
            if f"sanctuary: HUD P1 {opening}\n" not in restored:
                raise ValueError("Native HUD did not restore the original damage on undo")
        if not solo and os.getenv("COOP_TEST_HEAL_UNDO")=="1":
            check_undo(last_room,opening)
        if os.getenv("COOP_TEST_ROOM_EDGE")=="1":
            # The real fighter takes one point at a time off camera. The
            # agreed carryover must still be restored after each such tick.
            changed = [(f,p) for (f,p),t in data.items() if f>0 and t.damage!=data[f-1,p].damage]
            if not changed or any(p or data[f,p].x>-125 or data[f,p].damage!=data[f-1,p].damage+1
                                  for f,p in changed):
                raise ValueError("Expected isolated off-camera damage in Sanctuary")
            shown = list(map(int, re.findall(r"sanctuary: HUD P1 (\d+)",accepted)))
            shown = shown[shown.index(0):]
            if shown[-1]!=0 or any(a and b for a,b in zip(shown,shown[1:])):
                raise ValueError("Incidental damage persisted instead of the agreed heal")
        elif any(t.damage!=data[0,p].damage for (f,p),t in data.items() if f>=0):
            raise ValueError("Preview changed fighter damage before leaving Rest")
        if replay_setup(room)[0]!=85 or {p for _,p in data}!={0,1}:
            raise ValueError("Expected the two teammates alone in Rest")
        if not any(f>0 and p==0 and t.y>8 for (f,p),t in data.items()):
            raise ValueError("P1 did not jump")
        for port in range(1 if solo else 2):
            if not any(f>0 and p==port and t.x>0 for (f,p),t in data.items()):
                raise ValueError(f"P{port+1} did not cross the room midpoint on seat {seat}")
        next_fight = (base / f"Encounter-{combat:03}.slp").read_bytes()
        plan = re.search(rf"game {combat} fight 2/\d+ stage (\d+) pair (\d+) (\d+)",log)
        stage,a,b,_,_=replay_setup(next_fight)
        if not plan or int(plan[1])!=stage or sorted(map(int,plan.groups()[1:]))!=sorted((a,b)):
            raise ValueError("Unexpected fight after portal")
        start = frames(next_fight)
        first = min(start)[0]
        if [start[first,i].damage for i in (0,1)] != [0,int(carry[1])]:
            raise ValueError("Wrong starting damage after portal")
        stops.append(data)
    if stops[0]!=stops[1]:
        raise ValueError("Sanctuary replays disagree")
    for game in range(2,combat):
        if not solo:
            verify_pair(root, game, opening_damage(root), stocks=(1, 1))


def verify_custom_rules(data, log, seat):
    pos = game_start(data)
    if ("lineup: Themed goals Teamwork finale Encore" not in log or "20XX CPUs off" not in log or
            data[pos+0x10] != 1 or data[pos+0x25:pos+0x2d].hex() != "fffffff88012608f"):
        raise ValueError(f"Wrong Themed lineup, Progressive opener or Curated items on seat {seat}")


def verify_classic(root, games):
    # The replay's Game Start contains what the engine actually received.
    expected = [(28, 2, 20, 5, 5), (8, 6, 1, 5, 5), (8, 6, 1, 5, 5)]
    for seat in ("0", "1"):
        log = session_log(root / seat)
        if os.getenv("COOP_TEST_RULES") == "1":
            data = (root / seat / "Encounter-001.slp").read_bytes()
            verify_custom_rules(data,log,seat)
        plans = re.findall(r"classic: seed 33811 game ([^\r\n]+)", log)
        if plans != ["1 fight 1/13 stage 28 pair 2 20 level 5 hearts 3",
                     "2 fight 2/13 stage 8 pair 6 1 level 5 hearts 3",
                     "3 fight 2/13 stage 8 pair 6 1 level 5 hearts 3"][:games]:
            raise ValueError(f"Classic route or continue changed on seat {seat}: {plans[:4]}")
        if games == 3 and (log.count("play: continue fight 2 after game 2") != 1 or
                           re.findall(r"coop: split vote hearts (\d+)", log) != ["4"]):
            raise ValueError(f"Unexpected votes or continue on seat {seat}")
        # Check the first bonus against confirmed stocks and elapsed simulation frames.
        teamwork = os.getenv("COOP_TEST_RULES") == "1" or os.getenv("COOP_TEST_TEAMWORK") == "1"
        goal = "Fast Friends" if teamwork else "Stand Together"
        survived = re.findall(r"coop: game 1 port [01] stocks (\d+)", log)
        earned = survived == ["1", "1"]
        if teamwork:
            progress = re.search(r"goal: game 1 frames (\d+) progress (\d+)/(\d+)", log)
            if not progress:
                raise ValueError("Missing teamwork progress")
            earned = earned and 0 < int(progress[1]) <= 3600
            if (int(progress[2]),int(progress[3])) != (int(earned), int("1" in survived)):
                raise ValueError("Unexpected challenge count")
        note = "earned hearts 4 total 1" if earned else "missed hearts 3 total 0"
        if survived==["0","0"]:
            note = "open hearts 3 total 0"
        if len(survived) != 2 or re.findall(r"challenge: ([^\r\n]+)", log) != [f"game 1 {goal} {note}"]:
            raise ValueError(f"Incorrect challenge payout on seat {seat}")
        if games == 3 and ("coop: next A 0 B 8 hearts 3" not in log or not earned):
            raise ValueError(f"Missing immediate bonus spend on seat {seat}")
        for i, plan in enumerate(expected[:games], 1):
            path = root / seat / f"Encounter-{i:03}.slp"
            if replay_setup(path.read_bytes()) != plan:
                raise ValueError(f"Wrong stage, CPUs or levels in {path.name} on seat {seat}")


def verify_goal_retry(root):
    """The Hard opener has one continue. Two wipes never settle a goal."""
    from full_classic import confirmed_history, final_players

    for seat in ("0","1"):
        history=session_log(root/seat)
        if "record: v" in history or (root/"career").exists():
            raise ValueError("Virtual retry earned career credit on seat "+seat)
        replay=(root/seat/"Encounter-002.slp").read_bytes()
        verify_custom_rules(replay,history,seat)
        if replay_setup(replay)!=(28,2,20,5,5):
            raise ValueError("Different retry stage, pair or level on seat "+seat)
    log=confirmed_history(root)
    if log.count("play: continue fight 1 after game 1")!=1:
        raise ValueError("Expected one shared continue")
    for game, state in ((1,"open"),(2,"unfinished")):
        verify_pair(root,game,(0,0,0,0))
        replay=(root/"0"/f"Encounter-{game:03}.slp").read_bytes()
        battle=frames(replay)
        if final_players(battle)!=(None,None):
            raise ValueError(f"Unexpected survivors on attempt {game}")
        plan=f"classic: seed 33811 game {game} fight 1/13 stage 28 pair 2 20 level 5 hearts 3"
        result=f"challenge: game {game} Fast Friends {state} hearts 3 total 0"
        clock=f"goal: game {game} frames {max(battle)[0]+133} progress 0/0"
        if any(log.count(s)!=1 for s in (plan,result,clock)):
            raise ValueError(f"Incorrect {state} goal, clock or balance on attempt {game}")
    print("PASS both attempts, one shared continue and zero settled goals",flush=True)


def verify_scores(root, count, *, classic=False, visits=False, first=1):
    # Independently check the game's totals against both finalized recordings.
    for seat in ("0", "1"):
        path = root / seat
        log = session_log(path)
        for game in range(first, count + 1):
            if game == first or (game == 3 and not classic):  # A retry after the two-fight practice Run.
                totals = [[0, 0., 0.], [0, 0., 0.]]
                outs = 0
            attackers = {}
            recording = (path / f"Encounter-{game:03}.slp").read_bytes()
            if visits and replay_setup(recording)[0]==85:
                if f"score: game {game} " in log:
                    raise ValueError("Rest added to combat stats")
                continue
            states = frames(recording, attackers=attackers)
            for port in range(4):
                samples = sorted((f, s) for (f, p), s in states.items() if port == p)
                for (_, prev), (frame, state) in zip(samples, samples[1:]):
                    delta = max(0, state.damage - prev.damage)
                    if port < 2:
                        totals[port][2] += delta
                    else:
                        ko = state.stocks < prev.stocks
                        outs += ko
                        player = attackers[frame, port]
                        if player < 2:
                            totals[player][0] += ko
                            totals[player][1] += delta
            expected = f"score: game {game} cpu outs {outs}" + "".join(
                f" | {ko} KO {dealt:.2f} dealt {taken:.2f} taken" for ko, dealt, taken in totals)
            if expected not in log:
                raise ValueError(f"Missing or incorrect score on seat {seat}, expected {expected}")


def exercise(process, mode, profile):
    native = mode.startswith("native")
    classic = os.getenv("COOP_TEST_CLASSIC") == "1"
    milestone = os.getenv("COOP_TEST_MILESTONE") == "1"
    full_run = os.getenv("COOP_TEST_NATIVE_RUN") == "1"
    journey = os.getenv("COOP_TEST_JOURNEY")
    rematch = os.getenv("COOP_TEST_NATIVE_REMATCH") == "1"
    wine = native and bool(os.getenv("COOP_WINE_TEST"))
    pair = mode == "pair-practice" or native
    solo = mode in ("audio", "game-select", "early-forge", "fight-captain", "solo", "setup", "reselect", "fight-solo") or (mode in RUNS and RUNS[mode].solo)
    live_run = mode=="pro-solo" or os.getenv("COOP_TEST_LIVE_RUN")=="1"
    practice = not live_run and mode not in ("audio", "game-select", "early-forge", "fight-captain", "play", "native-live", "solo", "setup", "reselect")
    # Use only the display and cookie created by our own xvfb-run child.
    number, cookie = process.stdout.readline().strip().split(" ", 1)
    if not re.fullmatch(r":\d+", number) or number == os.getenv("DISPLAY"):
        raise RuntimeError("Expected a private Xvfb display")
    os.environ["XAUTHORITY"] = cookie
    server = display.Display(number)
    desktop = os.getenv("COOP_TEST_DESKTOP") == "1"
    fullscreen = desktop and os.getenv("COOP_TEST_FULLSCREEN") == "1"
    back_test = desktop and os.getenv("COOP_TEST_DESKTOP_BACK")=="1"

    def clients():
        root_window = server.screen().root
        if fullscreen:
            # The window manager reparents each client inside a frame.
            ids = root_window.get_full_property(server.intern_atom("_NET_CLIENT_LIST"), X.AnyPropertyType)
            return [server.create_resource_object("window", i) for i in ids.value] if ids else []
        return root_window.query_tree().children

    def check_display(w, label):
        geometry = w.get_geometry()
        actual = (geometry.width, geometry.height)
        expected = ((server.screen().width_in_pixels, server.screen().height_in_pixels)
                    if fullscreen else (960, 580) if label == "launcher" else (1152, 648))
        if actual != expected:
            raise ValueError(f"{label} expected {expected}, got {actual}")
        print(f"PASS {label} {actual}", flush=True)

    if desktop:
        # This display belongs to xvfb-run. The desktop entry must respond
        # to real key events and relinquish its window before the game starts.
        def find_menu():
            for w in clients():
                try:
                    if w.get_attributes().map_state==X.IsViewable and w.get_wm_name()=="The Last Heart":
                        return w
                except BadWindow:
                    continue

        def launch_from_menu(keys):
            deadline = time.monotonic()+15
            while True:
                menu = find_menu()
                if menu: break
                if process.poll() is not None or time.monotonic()>deadline:
                    raise RuntimeError("No desktop menu")
                time.sleep(.1)
            menu.set_input_focus(X.RevertToParent,X.CurrentTime)
            server.sync()
            time.sleep(.25)
            for name in keys + ["Return"]:
                if name == "Return":
                    time.sleep(.4)
                    # SDL may recreate its X window for an accelerated surface.
                    menu = find_menu()
                    if not menu:
                        raise RuntimeError("Launcher disappeared before confirming")
                    check_display(menu, "launcher")
                    menu.set_input_focus(X.RevertToParent, X.CurrentTime)
                for event in (X.KeyPress,X.KeyRelease):
                    xtest.fake_input(server,event,server.keysym_to_keycode(XK.string_to_keysym(name)))
                    server.sync()
                    time.sleep(.12)
            import select
            if not select.select([process.stdout],[],[],15)[0]:
                raise TimeoutError("Desktop selection did not start a campaign")
            if any(w.id==menu.id for w in clients()):
                raise ValueError("Desktop selector still active")

        desktop_mode=os.getenv("COOP_TEST_MODE","classic")
        cycles=("classic","adventure","roguelike").index(desktop_mode)
        # In the Back rehearsal the first launch starts on the grid one
        # campaign earlier. The second launch must recover the row and route.
        keys = (["Down"] if mode=="play" else []) + ["z"]*((cycles-1)%3 if back_test else cycles)
        keys += ["Right","y"] if back_test else ["Right"]
        if fullscreen:
            keys.append("F11")
        launch_from_menu(keys)
    line = process.stdout.readline().strip()
    print(line, flush=True)
    if not line.startswith("Local co-op logs: "):
        raise RuntimeError("Window did not start")
    root = Path(line.split(": ", 1)[1])

    def queue(name):
        (root / name).write_bytes(subprocess.check_output(["tc", "-j", "-s", "qdisc", "show", "dev", "lo"]))

    if native:
        (root / "caps").write_text("".join(line for line in Path("/proc/self/status").read_text().splitlines(True)
                                          if line.startswith("Cap")))
        queue("before.json")

    def wait_for(predicate, label, seconds=120):
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            if process.poll() is not None:
                raise RuntimeError(f"Window exited while waiting for {label}")
            if value := predicate():
                return value
            time.sleep(.15)
        raise TimeoutError(label)

    def window(title=None):
        for w in reversed(clients()):
            try:
                if w.get_attributes().map_state == X.IsViewable and w.get_geometry().width > 200:
                    if title is None or w.get_wm_name() == title:
                        return w
            except BadWindow:
                # Wine startup windows can disappear after query_tree().
                continue

    def press(*names, hold=.24, title=None, during=None):
        w = wait_for(lambda: window(title), title or "window", 20)
        w.set_input_focus(X.RevertToParent, X.CurrentTime)
        for event, duration in ((X.KeyPress, hold), (X.KeyRelease, .24)):
            for name in names:
                xtest.fake_input(server, event, server.keysym_to_keycode(XK.string_to_keysym(name)))
            server.sync()
            time.sleep(duration)
            if during and event == X.KeyPress:
                during()

    def logged(pattern, seconds=None):
        seats = ("0","1") if pair else ("0",)
        wait_for(lambda: all(re.search(pattern, session_log(root / seat))
                             for seat in seats), pattern, seconds or (360 if wine and classic else 180))
        time.sleep(.5)

    # Mesa software rendering may show a warning before the game window.
    wait_for(window, "initial window", 20)
    time.sleep(2)
    for _ in range(2 if pair else 1):
        if (wait_for(window, "game window", 20).get_wm_class() or ("",))[0] == "zenity":
            press("Return")
            time.sleep(.5)
    host, guest = ("Last Heart - Host", "Last Heart - Guest") if pair else (None,None)
    if wine:
        guest = "Melee Unlocked"
    if pair and (root / "seats").exists():
        raise ValueError("Separate clients must not share controller memory")
    for title in (host,guest):
        wait_for(lambda: (w := window(title)) and (
            (wine and title == guest) or (w.get_wm_class() or ("",))[0] == "melee_source"), "game", 45)
    time.sleep(3)
    for side in ("0", "1"):
        settings = (root / side / "settings.ini").read_text().splitlines()
        if ("showping 0" in settings) != (not pair):
            raise ValueError(f"Wrong ping display for seat {side}, paired={pair}")

    def confirm():
        press("f",title=host)
        if not solo:
            press("f" if pair else "j",title=guest)

    def resize(width):
        window().configure(width=width, height=648)
        server.sync()
        time.sleep(1)

    def capture(label, title=None):
        if os.getenv("COOP_CAPTURE"):
            target = window(title)
            if title:
                # The guest and host can overlap on our private Xvfb display.
                # XGetImage cannot read hidden pixels from a covered window.
                target.configure(stack_mode=X.Above)
                server.sync()
                time.sleep(.35)
            subprocess.run(["import", "-silent", "-window", str(target.id), str(root / (label+".png"))],
                           env=dict(os.environ, DISPLAY=number, XAUTHORITY=cookie), check=True)

    def capture_partner(label):
        if not os.getenv("COOP_CAPTURE"):
            return
        if team_select:
            # The new CPU coin can still be moving when the CSS reports
            # its destination. Wait for two 60-frame markers before capture.
            def frames_drawn():
                return session_log(root/"0").count("gx sources:")
            start=frames_drawn()
            wait_for(lambda: frames_drawn()>=start+2,"partner portrait",40)
        capture(label)
        resize(864)
        capture(label+"-narrow")
        resize(1152)

    def close_host():
        w = window(host)
        w.send_event(protocol.event.ClientMessage(window=w, client_type=server.intern_atom("WM_PROTOCOLS"),
                     data=(32, [server.intern_atom("WM_DELETE_WINDOW"), X.CurrentTime, 0, 0, 0])))
        server.sync()
        server.close()
        if process.wait(timeout=45 if wine else 20):
            raise RuntimeError("Window did not close cleanly")

    def check_roster_rules():
        if os.getenv("COOP_TEST_ROSTER_RULES") != "1":
            return
        for side,title in enumerate((host,guest) if pair else (host,)):
            def seen(event):
                return f"play: rules {event} seed 33811 seat {side}" in session_log(root/str(side))
            if side:
                press("y",title=title)
            else:
                # Move the actual glove from the leftmost portraits onto Rules.
                press("w",title=title,hold=1.15)
                press("d",title=title,hold=.54)
                capture("rules-highlight",title)
                press("f",title=title,hold=.55)
            wait_for(lambda: seen("review" if pair else "open"),"rules bar",10)
            capture(f"rules-open-{side}",title)
            press("2",title=title)
            press("d",title=title)
            if not pair:
                resize(864)
                press("j","Right","p",hold=.45)
            capture(f"rules-change-{side}",title)
            press("f" if pair else "g",title=title,hold=.6)
            wait_for(lambda: seen("close"),"close rules",10)
            capture(f"rules-closed-{side}",title)
            log=session_log(root/str(side))
            if seen("apply") or "play: screen 1 ballot" in log or "play: settings " in log:
                raise ValueError("Closing rules changed the route or readied a player")
            if not pair:
                resize(1152)

    def release_over(guide,held,label,attempt=None,title=None):
        # Keep one keyboard control down across a guide release. Use the
        # same key events as live play, only on this private test display.
        key=server.keysym_to_keycode(XK.string_to_keysym(held))
        def start():
            xtest.fake_input(server,X.KeyPress,key)
            server.sync()
            time.sleep(.2)
        try:
            press(guide,hold=.45,during=start,title=title)
            time.sleep(.95)
            capture(label,title)
            if os.getenv("COOP_CAPTURE") and not fullscreen and not pair:
                resize(864)
                capture(label+"-narrow")
                resize(1152)
            if attempt:
                press(attempt,hold=.36,title=title,during=lambda: capture(label+"-both",title))
                capture(label+"-after",title)
        finally:
            xtest.fake_input(server,X.KeyRelease,key)
            server.sync()
        time.sleep(.4)

    check_guides=os.getenv("COOP_TEST_MENU_RELEASE")=="1"

    def hover_portrait(second=False,title=None):
        # Start against the upper bound even if a software-rendered window
        # needs more than a second to move the glove past the bottom row.
        press("Up" if second else "w",title=title,hold=2.1)
        press("Down" if second else "s",title=title,hold=.15)

    if back_test:
        for first in (True,False):
            logged(r"\[frame 720\]")
            check_display(window(), "roster")
            capture("empty")
            if check_guides and first:
                release_over("r","d","grid-blocked","f" if solo else "j")
                capture("grid-neutral")
            if not fullscreen:
                resize(864)
                capture("empty-narrow")
                resize(1152)
            press("y")
            capture("rules-before-return")
            press("g",hold=1)
            if not first:
                logged("play: rules close",10)
                hover_portrait()
            press("f")
            if not first:
                logged("play: team event 3 accepted 1",10)
            capture("before-lift")
            press("g",hold=1,during=lambda: capture("held-lift"))
            if not first:
                logged("play: team event 4 accepted 1",10)
            if not solo:
                press("k",hold=1)
                if first:
                    press("j")
                    press("g",hold=1)
                    press("k")
            # Stop midway, then retry. Keep the second hold down while the
            # launcher reclaims the display to catch accidental double Back.
            press("g",hold=.24,during=lambda: capture("short-hold"))
            if find_menu() or "play: return to campaign menu" in session_log(root/"0"):
                raise ValueError("A lift, cancel or short tap exited character select")
            press("g",hold=.35,during=lambda: wait_for(find_menu,"return from empty roster",15))
            time.sleep(.6)
            wait_for(find_menu,"menu after release",5)
            check_display(find_menu(),"launcher")
            capture("back-menu")
            for side in ("0","1"):
                log=session_log(root/side)
                if any(event in log for event in ("play: screen 1 ballot","classic: seed","record: v")):
                    raise ValueError("Back started or credited a fight")
            if "play: return to campaign menu" not in session_log(root/"0"):
                raise ValueError("Lost the local return request")
            launch_from_menu(["z","y"] if first else [])
            line=process.stdout.readline().strip()
            if not line.startswith("Local co-op logs: "):
                raise ValueError(f"Missing new room after Back: {line}")
            previous=root
            root=Path(line.split(": ",1)[1])
            if previous==root:
                raise ValueError("Reused a room after returning to the campaign menu")
            print("PASS return from", "grid" if first else "Doubles", flush=True)
            print(line,flush=True)
            wait_for(lambda: (root/"0/output").is_file(),"new local roster",20)

    def select_team():
        logged(r"\[frame 720\]")
        if desktop:
            check_display(window(host), "roster")
        capture("roster",host)
        if pair:
            capture("roster-guest",guest)
        elif not fullscreen:
            resize(864)
            capture("narrow")
            resize(1152)
        press("p",title=host)
        team_fighters = []
        for i in range(1 if solo else 2):
            title = guest if i else host
            side = str(i if pair else 0)
            second = i and not pair
            op = 17 if second else 3
            def events():
                return re.findall(rf"play: team event {op} accepted 1 coins (-?\d+) (-?\d+)",session_log(root/side))
            if events():
                raise ValueError("Default fighter was picked without input")
            hover_portrait(second,title)
            capture(f"hover-{i}",title)
            if check_guides and (solo or second or pair):
                label="roster-blocked"+("-guest" if pair and i else "")
                release_over("r","d",label,"j" if second else "f",title)
                if events():
                    raise ValueError("The installed roster picked through the map release")
                if second:
                    before=session_log(root/"0").count("play: team event 4 accepted 1")
                    release_over("u","Right","roster-p2","g")
                    if session_log(root/"0").count("play: team event 4 accepted 1")!=before:
                        raise ValueError("The installed roster lifted a coin through the map release")
                capture("roster-resumed"+("-guest" if pair and i else ""),title)
            press("j" if second else "f",title=title)
            wait_for(lambda: len(events())==1,f"P{i+1} pick",10)
            press("k" if second else "g",title=title)
            wait_for(lambda: f"play: team event {op+1} accepted 1" in session_log(root/side),f"P{i+1} lift",10)
            time.sleep(.65)
            press("j" if second else "f",title=title)
            wait_for(lambda: len(events())==2,f"P{i+1} reselect",10)
            team_fighters.append(int(events()[-1][i]))
        check_roster_rules()
        press("1",title=host)
        if not solo:
            press("2" if pair else "8",title=guest)
        capture("team-ready",host)
        if pair:
            capture("guest-ready",guest)
            press("p",title=guest)
            capture("guest-wait",guest)
        if "play: screen 1 ballot" in session_log(root/"0"):
            raise ValueError("Early Start or pick launched the fight")
        print("Team picks",team_fighters,flush=True)
        return team_fighters

    team_select = (os.getenv("SELECT") in ("native", "doubles") and mode in ("play", "native-live", "fight-couch")
                   or os.getenv("SELECT")=="doubles" and mode in ("fight-solo", "reselect"))
    switch_mode = os.getenv("COOP_TEST_SWITCH")=="1"
    def inspect_rules():
        # Cancel the draft, then prove the original opener survived.
        for key in "ys":
            press(key,title=host)
        capture("hint-length",host)
        for key in "2s":
            press(key,title=host)
        capture("hint-level",host)
        for key in ("1ssssd" if solo else "1sssd"):
            press(key,title=host)
        capture("hint-stages",host)
        for key in "2ssd":
            press(key,title=host)
        capture("hint-lineup",host)
        press("s",title=host)
        capture("hint-goals",host)
        resize(864)
        capture("hint-goals-narrow",host)
        for key in ("a","a"):
            press(key,title=host)
        capture("hint-off-narrow",host)
        resize(1152)
        press("g",title=host)
        if "play: settings " in session_log(root/"0"):
            raise ValueError("Cancelling Rules applied a change")

    hints = os.getenv("COOP_TEST_RULE_HINTS")=="1"
    retain_rules = mode == "reselect" and os.getenv("COOP_TEST_KEEP_RULES") == "1"
    retain_pro = mode=="reselect" and os.getenv("COOP_TEST_PARTNER")=="1" and team_select
    if team_select:
        team_fighters = select_team()
        if hints: inspect_rules()
        if mode=="play" and os.getenv("COOP_TEST_PLAYER_ROUTE")=="1":
            # Exercise a real pre-fight edit and use the game's level-one AI for
            # the couch opener, with two human ports driven only by key events.
            for key in "ysssaf":
                press(key,title=host)
            logged("play: settings 7 Easy Curated Vanilla Off",10)
        if retain_pro:
            # No CLI flag. Choose a trained partner from the level row, then
            # move from Falco to Yoshi before the first launch.
            for key in "y2sddd":
                press(key,title=host)
            capture("partner-level")
            press("w")
            press("a")
            if local_plus():
                press("a")
            resize(864)
            capture("partner-fighter")
            resize(1152)
            press("f")
            logged("partner 17 level Pro",10)
            logged(r'css-state: .*"p2":\{"kind":"CPU","fighter":17,',10)
            capture_partner("partner-ready")
        elif retain_rules:
            # Change partner, partner level, difficulty and stage pool.
            for key in "y2asd1sdsssdf":
                press(key, title=host)
            logged("play: settings 7 Normal Competitive Competitive Off partner 19 level 8", 10)
        if desktop:
            # The same shortcut should be a no-op while the game owns the pads.
            duplicate=subprocess.run(["tools/desktop/launch"],env=dict(os.environ,DISPLAY=number,COOP_VIRTUAL="1",SDL_VIDEODRIVER="x11"),
                                     capture_output=True,timeout=4,check=True)
            if duplicate.stdout: raise ValueError("Duplicate desktop launch")
        if pair and os.getenv("COOP_TEST_SELECT_LEAVE")=="1":
            close_host()
            for side in ("0","1"):
                log=session_log(root/side)
                if "play: screen 1 ballot" in log or "classic: seed" in log or "record: v" in log:
                    raise ValueError("A disconnected selection started a game")
            print("PASS host left after guest Ready, no fight and no credit")
            return
        if mode in ("play","native-live","reselect"):
            press("p",title=host)
    if mode == "audio":
        # The WAV dump taps game effects before separate music and UI mixing.
        # Wait beyond the scripted A press 100 frames into character select.
        log = root / "0"
        wav = log / "effects.wav"
        logged("scene: major 08 minor 00")
        logged(r"\[frame 900\]")
        if not wav.exists() or "jukebox: song" not in session_log(log):
            raise ValueError("Expected a game effects dump and lobby music")
        if any(wav.read_bytes()[44:]):
            raise ValueError("Hidden menu effects reached the idle Solo lobby")
        mix = log / "mix.raw"
        if not mix.exists() or not any(mix.read_bytes()[-192000:]):
            raise ValueError("Menu music missing from the final output")
        confirm()
        confirm()
        logged("online frame 120 wall")
        wait_for(lambda: any(wav.read_bytes()[44:]), "audible fight effects", 30)
        print("PASS quiet Solo menu, music playing and fight effects present")
        return
    if mode in ("game-select", "fight-captain", "fight-solo", "fight-couch"):
        captain = captain_practice(os.getenv("ROUTE","")) if mode == "fight-captain" else None
        plus = int(os.getenv("COOP_TEST_PLUS","0"))
        seed = plus or (captain.seed if captain else 33811)
        game_select = mode == "game-select" or (captain and captain.native)
        if game_select:
            logged(r"\[frame 780\]")
            effects = root / "0/effects.wav"
            if not effects.exists() or any(effects.read_bytes()[44:]) or "play: game coin" in session_log(root/"0"):
                raise ValueError("Game selected a fighter or played effects before player input")
            capture("roster")
            press("p")  # no coin
            press("w", hold=.26)
            press("f")
            logged(r"play: game coin [0-9]+", 8)
            capture("coin")
            press("g")
            logged("play: game coin -1", 8)
            press("d", hold=.12)
            press("f")
            logged(r"(?s)play: game coin -1.*play: game coin [0-9]+", 8)
            resize(864)
            capture("changed")
            resize(1152)
            check_roster_rules()
            press("y")
            press("2")
            press("a")
            capture("partner")
            press("f")
            logged("partner 19 level 7", 8)
            press("2")
            capture("roster-ready")
            picks = re.findall(r"play: game coin (-?\d+)", session_log(root/"0"))
            if (len(picks)!=3 or picks[1]!="-1" or picks[0]==picks[2] or
                    "play: screen 1" in session_log(root/"0") or not any(effects.read_bytes()[44:])):
                raise ValueError(f"Expected two distinct picks, sound and no launch before Start: {picks}")
            press("p")
        else:
            capture("practice-lobby")
            press("h")
        if switch_mode:
            # Enter practice from a complete Run without changing the seed.
            if not solo: press("l")
            press("y")
            press("2")
            for _ in range(4 if solo else 2): press("s")
            capture("full-mode")
            press("d")
            capture("single-mode")
            resize(864)
            capture("single-mode-narrow")
            press("s")
            for _ in range(1 if solo else 4): press("a")  # 7 of 7 or 10 of 13
            capture("matchup-narrow")
            press("f")
            resize(1152)
            capture("practice-selected")
        elif not solo and os.getenv("COOP_TEST_PRO")!="1":
            # Start on nine, edit the fight on the visible seat and check both.
            press("l")
            for key in "y2sssd": press(key)
            capture("practice-settings")
            press("f")
            resize(864)
            capture("practice-selected")
        if plus and solo and not team_select:
            # The local grid starts with Falco. Move right to Fox, then Luigi.
            for key in "y2ddf":
                press(key)
            logged("partner 7 level Pro",10)
            capture_partner("luigi-ready")
        if team_select:
            if solo:
                press("y")
                press("2")
                press("a")
                base_partner = not plus and os.getenv("COOP_TEST_PARTNER")=="1"
                if base_partner and local_plus():
                    press("a")
                press("f")
                chosen = 17 if base_partner else 19
                level = "Pro" if base_partner or plus else "7"
                logged(f"partner {chosen} level {level}", 8)
                logged(r'css-state: .*"p2":\{"kind":"CPU","fighter":'+str(chosen)+',',10)
                capture_partner("partner-ready")
                team_fighters.append(chosen)
            press("p")
        elif not game_select:
            confirm()
            confirm()
        for i in (1, 2):
            started = f"classic: seed {seed} game {i} "
            logged(started)
            if os.getenv("COOP_TEST_BATTLE_INPUTS")=="1":
                from journey_window import play_battle
                play_battle(started,i,lambda:session_log(root/"0"),wait_for,press,capture,solo,
                            from_left=not team_select)
            else:
                wait_for(lambda: "online frame 120 wall" in session_log(root/"0").split(started)[-1],
                         "manual movement")
                press("a", *([] if solo else ["Right"]), hold=3 if team_select else 1.2)
                if captain and i == 2:
                    resize(864)
                capture(f"practice-fight-{i}")
            wait_for(lambda: all(f"score: game {i} " in session_log(root/s) for s in ("0","1")),
                     "confirmed result", 480 if os.getenv("COOP_TEST_PARTNER")=="1" else 240)
            # Game! can still be playing after the report. Wait for this
            # attempt's interactive screen before pressing either player's A.
            logged(rf"(?s)score: game {i} .*?play: screen [45] ballot")
            capture(f"practice-result-{i}")
            if i==1:
                press("f")
                if not solo:
                    time.sleep(1)
                    if "play: retry after game" in session_log(root/"0"):
                        raise ValueError("Couch retry started without P2")
                    capture("practice-wait")
                    # Withdraw P1 before P2 joins. A single B must not tear
                    # down the room or leave P1 armed for the next press.
                    press("g")
                    press("j")
                    time.sleep(.6)
                    log=session_log(root/"0")
                    if "play: retry after game" in log or "return to character select" in log:
                        raise ValueError("P1 could not withdraw a pending retry")
                    capture("practice-p2-ready")
                    press("f")
        verify_matchup(root, solo, int(picks[2]) if game_select else None, captain)
        if team_select:
            for game in (1,2):
                verify_selection(root,mode,2,team_fighters,game)
        if game_select:
            print("PASS native coin, undo, audio, settings, team and retry", picks)
        close_host()
        return
    if os.getenv("COOP_TEST_GALLERY") == "1":
        def trophies():
            capture("gallery",guest)
            press("f" if pair or solo else "j", "d", "y", "h",title=guest)
            if pair:
                capture("peer-lobby",host)
        press("q" if solo or pair else "o", title=guest, hold=.5, during=trophies)
        capture("back",guest)
        if any("chat: keyboard line opened" in session_log(root / seat) for seat in ("0", "1")):
            raise ValueError("A hidden chat box intercepted gallery controls")
    if hints and not team_select:
        inspect_rules()
    if mode == "setup":
        capture("lobby")
        press("y")
        press("2")  # Team & Options starts on Partner Fighter.
        if switch_mode:
            for _ in range(4): press("s")
            capture("single-mode")
            press("a")
            capture("full-mode")
            resize(864)
            capture("full-mode-narrow")
            resize(1152)
            press("1")
            press("2")
        doubles=os.getenv("COOP_TEST_DOUBLES")=="1"
        boss=os.getenv("COOP_TEST_BOSS")=="1"
        # Partner, strength, lineup, goals. Return to Run for length,
        # difficulty, original rivals, home stages, light items and finale.
        for key in "asdsdsd"+("d" if doubles else "")+"1dsdssasasssdds":
            press(key)
        press("a" if boss else "d")
        capture("settings")
        press("f")
        goals="Doubles" if doubles else "Teamwork"
        finale="Boss Duo" if boss else "Encore"
        logged(f"play: settings 13 Normal Home mix Vanilla Curated partner 19 level 8 Themed {goals} {finale}")
        capture("selected")
        press("d")
    if os.getenv("COOP_TEST_MAP_LENGTH") and os.getenv("COOP_TEST_ADAPTIVE")=="1":
        if os.getenv("SELECT")=="doubles":
            logged(r"\[frame 720\]")
        # Start on Competitive and pick both optional styles from Rules.
        # The same real keys should work from the grid and native team roster.
        for key in ("yssssaa" if solo else "ysssaa"):
            press(key,title=host)
        capture("pro-rules")
        press("a")
        press("a")
        capture("adaptive-rules")
        resize(864)
        capture("adaptive-rules-narrow")
        resize(1152)
        press("f")
        suffix = r"\+" if local_plus() else ""
        logged("play: settings "+os.environ["COOP_TEST_MAP_LENGTH"]+" Hard Curated Adaptive"+suffix+" Off",10)
        capture("adaptive-roster")
    if os.getenv("COOP_TEST_SCOUT") == "1":
        p2 = not pair and not solo
        def scout():
            capture("opener",guest)
            for n in range(2):
                press("Right" if p2 else "d",title=guest)
                if journey and not n:
                    capture("fork-preview",guest)
                    if not pair:
                        resize(864)
                        capture("fork-preview-narrow")
                        resize(1152)
            capture("third",guest)
            if milestone or mode in RUNS or mode in ("setup","milestone"):
                press("j" if p2 else "f",title=guest)
                capture("next-duo",guest)
            press("Down" if p2 else "s",title=guest)
            capture("scout-finale",guest)
            if os.getenv("COOP_TEST_MAP_LENGTH"):
                press("a")
                capture("last-fork")
                resize(864)
                capture("last-fork-narrow")
                resize(1152)
            press("Up" if p2 else "w",title=guest)
            press("j" if p2 else "f", "y", "l" if p2 else "h", title=guest)
            if pair:
                capture("host-select",host)
        press("u" if p2 else "r",title=guest,hold=.5,during=scout)
        capture("scout-return",guest)
        for side in ("0","1"):
            if "chat: keyboard line opened" in session_log(root / side):
                raise ValueError("A hidden chat box intercepted route controls")
        if os.getenv("COOP_TEST_MAP_LENGTH"):
            if "play: screen 1 ballot" in session_log(root/"0"):
                raise ValueError("Browsing changed the campaign state")
            close_host()
            return
    if not team_select and not practice and not solo:
        press("d" if pair else "Right",title=guest)
    manual_select=live_run or mode in ("solo","setup","reselect","early-forge") or (classic and mode in ("play","native-live"))
    test_select=manual_select and os.getenv("COOP_TEST_SELECT")=="1"
    team=0 if not test_select else 1 if solo else 2
    if test_select and not team_select:
        capture("roster-grid",host)
        press("s",title=host)
        press("f",title=host)
        press("d",title=host)  # placed, so no movement
        capture("placed",host)
        press("g",title=host)
        press("w",title=host)
        press("2" if solo else "1",title=host)  # blue in Solo, green in co-op
        if not solo:
            press("2" if pair else "8",title=guest)  # P2 cannot override the team
        capture("changed",guest)
        if not pair:
            resize(864)
            capture("narrow")
            resize(1152)
    sweep=os.getenv("COOP_TEST_SWEEP")
    if not team_select and (pair or sweep=="1"):
        press("h",title=host)
        if sweep:
            capture("sweep-request",host)
            if pair:
                capture("sweep-invite",guest)
        if sweep=="skip":
            if manual_select: press("f",title=guest)
            press("f",title=guest)
            capture("sweep-skipped",host)
        elif pair:
            if sweep=="1":
                press("h",title=host)
                capture("sweep-withdrawn",guest)
                press("h",title=guest)
                capture("sweep-reverse",host)
                press("h",title=host)
            else:
                press("h",title=guest)
        elif not solo:
            press("l")
        if sweep=="1":
            capture("sweep-on",guest)
    if manual_select and not team_select:
        if sweep=="skip": press("f",title=host)
        else: confirm()
        if test_select:
            capture("selected-both",host)
            if "play: screen 1 ballot" in session_log(root/"0"):
                raise ValueError("Selection skipped Ready")
    if team_select:
        team=2
        test_select=True
    elif sweep=="skip":
        press("f",title=host)
    else:
        confirm()
    if sweep=="1":
        logged("play: Clean Sweep enabled on seat")
    partner_run = mode=="solo" and os.getenv("COOP_TEST_PARTNER")=="1"
    walking = partner_run or (os.getenv("SANCTUARY", "walk") == "walk" and mode in ("practice", "setup", "native"))
    pro_fork=os.getenv("COOP_TEST_PRO_FORK")
    if os.getenv("COOP_TEST_PLAYER_ROUTE")=="1" or mode=="early-forge" or pro_fork:
        from journey_window import exercise_player_route
        early=mode=="early-forge"
        campaign="adventure" if pro_fork else "roguelike" if early else desktop_mode
        completed=exercise_player_route(root,campaign,wait_for,press,confirm,capture,verify_pair,solo,
                                        [2] if early or pro_fork else team_fighters,early_forge=early,pro_fork=pro_fork)
        verify_scores(root,completed,classic=True,visits=True)
        close_host()
        return
    if journey:
        from journey_window import exercise_journey
        scenes,visits=exercise_journey(root,journey,wait_for,press,confirm,capture,resize,verify_pair,
                                      solo,host,guest,mode,release_over if check_guides else None)
        verify_scores(root,scenes,classic=True,visits=True)
        if not pair:
            from full_classic import exercise_new_run
            from journey_window import exercise_fresh_fork, journey_fixture
            run=journey_fixture(mode,journey)
            exercise_new_run(root,scenes,wait_for,press,capture,solo,run.length,run.seed+1)
            # Mode banners are printed once per process. The next fork
            # proves the new Run actually uses the same campaign.
            last=exercise_fresh_fork(root,scenes,journey,wait_for,confirm,capture,verify_pair,run,press)
            verify_scores(root,last,classic=True,first=scenes+1)
    elif full_run:
        import native_run
        from native.check import rehearsal_ai
        run_ai=rehearsal_ai(os.environ)
        scenes,visits=native_run.exercise(root,wait_for,press,confirm,capture,host,guest,rematch,
                                          release_over if check_guides else None,ai=run_ai)
    elif milestone:
        from full_classic import native_milestone
        native_milestone(root,wait_for,press,capture,host,guest)
    elif mode == "milestone":
        from full_classic import exercise_milestone

        exercise_milestone(root,wait_for,press,capture,resize,verify_pair)
        verify_scores(root,5,classic=True,visits=True)
    elif mode in RUNS:
        from full_classic import exercise_run
        scenes = exercise_run(root, wait_for, press, confirm, capture, resize, verify_pair, RUNS[mode])
        verify_scores(root, scenes, classic=True, visits=True)
        if mode in ("boss-easy","boss-solo"):
            from full_classic import exercise_new_run
            exercise_new_run(root,scenes,wait_for,press,capture,solo)
    elif walking:
        if os.getenv("COOP_CAPTURE") and (mode=="setup" or os.getenv("COOP_TEST_TEAMWORK")=="1" or os.getenv("COOP_TEST_DOUBLES")):
            logged("online frame 60 wall")
            capture("goal-live",host)
            if pair:
                capture("goal-guest",guest)
        if pair and os.getenv("COOP_TEST_DOUBLES")=="1" and os.getenv("COOP_CAPTURE"):
            logged("online frame 240 wall")
            capture("one-out",guest)
        if partner_run:
            from journey_window import play_battle
            def battle(scene):
                play_battle(f"classic: seed 33811 game {scene} ",scene,lambda:session_log(root/"0"),
                            wait_for,press,capture,True,from_left=True)
            battle(1)
            if "coop: defeat" in session_log(root/"0"):
                raise ValueError("Solo team lost the opener before the Sanctuary check")
        elif solo:
            logged("online frame 120 wall")
            press("a", hold=1.2)
            if mode=="setup" and os.getenv("COOP_CAPTURE"):
                logged("online frame 480 wall")
                capture("goal-ko")
        logged("sanctuary: movement ready")
        time.sleep(1.2)
        split = not solo and os.getenv("COOP_TEST_WALK_SPLIT") == "1"
        if split:
            capture("before-split",guest)
            press("f",title=host)
            logged("sanctuary: votes 1 0 ")
            press("d",hold=2.4,title=host)
            logged("sanctuary: split ballot 2 hearts 4")
            capture("revote",host)
            wait_for(lambda: session_log(root/"0").count("sanctuary: movement ready")==2,
                     "return to room after split", 60)
            time.sleep(1.1)
        capture("room",host)
        def room_frame():
            room=session_log(root/"0").rsplit("sanctuary: movement ready",1)[-1]
            return max(map(int,re.findall(r"slippi: online frame (\d+) wall",room)),default=0)
        if os.getenv("COOP_TEST_STRIKE"):
            press("1",hold=.30,title=host)
            logged(r"Sanctuary target 1 frame [0-9]+ attack mask 4",12)
            # The forward smash also carries Fox away from the Heart.
            ready=room_frame()+120
            wait_for(lambda: room_frame()>=ready,"smash recovery",25)
            capture("struck",host)
            press("2",hold=.30,title=host)
            ready=room_frame()+120
            wait_for(lambda: room_frame()>=ready,"return to station",25)
            capture("return-smash",host)
        def release_over_input(key,label,seat=None):
            # Release Z first while the other key is still physically down.
            xtest.fake_input(server,X.KeyRelease,server.keysym_to_keycode(XK.string_to_keysym(key)))
            server.sync()
            time.sleep(1)
            capture(label,seat)

        if os.getenv("COOP_TEST_COUCH_GUIDE")=="1":
            for seat,guide,forward,stats,other,held in (
                    (1,"q","d","h","Left","u"), (2,"o","Right","l","a","4")):
                def release_guide():
                    release_over_input(guide,f"p{seat}-released")
                    if seat==1:
                        # P2 holds shield. P1 tries to pick up a Heart too early.
                        press("f",during=lambda: capture("both-held"))
                    if os.getenv("COOP_CAPTURE"):
                        resize(864)
                        capture(f"p{seat}-released-narrow")
                        resize(1152)
                def browse():
                    capture(f"p{seat}-roster")
                    press(forward)
                    press(other)
                    capture(f"p{seat}-route")
                    press(stats)
                    capture(f"p{seat}-stats")
                    press(held,during=release_guide)
                press(guide,hold=.5,during=browse)
                time.sleep(.65)
            capture("resumed")
            if "sanctuary: votes " in session_log(root/"0"):
                raise ValueError("Opening the couch guide voted for a Heart")
        if mode=="setup" and os.getenv("COOP_CAPTURE"):
            resize(864)
            capture("room-narrow")
            resize(1152)
        if os.getenv("COOP_TEST_AIR_PICKUP")=="1":
            press("h",hold=.22,title=host,during=lambda: press("f",title=host))
        elif os.getenv("COOP_TEST_CROUCH_PICKUP")=="1":
            def low_pick():
                press("f",hold=.16,title=host,during=lambda: capture("pull",host))
                capture("spark",host)
                time.sleep(1.25)
            press("s",hold=.15,title=host,during=low_pick)
        else:
            press("f",title=host)
        logged("sanctuary: votes 1 1 " if solo else "sanctuary: votes 1 0 ")
        capture("offer",guest)
        if not pair and os.getenv("COOP_CAPTURE"):
            resize(864)
            capture("offer-narrow")
            resize(1152)

        def inspect():
            capture("roster",guest)
            if os.getenv("COOP_TEST_STATS")=="1":
                toggle="h" if solo or pair else "l"
                vote="f" if solo or pair else "j"
                press(toggle,title=guest)
                time.sleep(.8)
                capture("team-stats",guest)
                press(vote,"g" if solo or pair else "k","d" if solo or pair else "Right",title=guest)
                if not pair and os.getenv("COOP_CAPTURE"):
                    resize(864)
                    capture("stats-narrow")
                    resize(1152)
                press(toggle,title=guest)
                capture("back-to-roster",guest)
            if mode=="setup":
                press("f",title=guest)
                capture("room-duo",guest)
                press("w",title=guest)
            press("d" if solo or pair else "Right",title=guest)
            capture("route",guest)
            press("s" if solo or pair else "Down",title=guest)
            capture("finale",guest)
            if os.getenv("COOP_TEST_STATS")=="1":
                press(toggle,title=guest)
                capture("team-from-map",guest)
                press(toggle,title=guest)
                capture("back-to-map",guest)
            if pair:
                capture("peer-room",host)
            press("w" if solo or pair else "Up",title=guest)
            # None of these should turn into votes or a dash.
            press("g", "f" if pair else "j", "d", "Right",title=guest)
            if os.getenv("COOP_TEST_STATS")=="1" and (solo or pair):
                def release_over_shield():
                    release_over_input("q","release-shield",guest)
                    if pair:
                        capture("peer-during-release",host)
                press("r",title=guest,during=release_over_shield)

        press("q" if solo or pair else "o", hold=.5, during=inspect, title=guest)
        capture("return",guest)
        room_log = session_log(root/"0")
        if "sanctuary: votes 0 0" in room_log or "sanctuary: portal" in room_log or (
                not solo and "sanctuary: votes 1 1" in room_log):
            raise ValueError("A guide input reached the room")
        press("g",title=host)
        logged("sanctuary: votes 0 0 ")
        time.sleep(.8)
        capture("undone",host)
        press("s", hold=1.6,title=host)
        if not solo:
            press("f" if pair else "j",title=guest)
        logged("sanctuary: votes 1 1 ")
        if not solo and os.getenv("COOP_TEST_HEAL_UNDO")=="1":
            original = opening_damage(root)[0]
            if original:
                logged(r"(?s)sanctuary: votes 1 1 .*sanctuary: HUD P1 0\n")
            capture("agreed",guest)
            press("g",title=host)
            logged(rf"(?s)sanctuary: votes 0 1 .*sanctuary: HUD P1 {original}\n"
                   if original else "sanctuary: votes 0 1 ")
            capture("restored",guest)
            # Re-accept the other player's proposal from the same position.
            press("f",title=host)
            logged(r"(?s)sanctuary: votes 0 1 .*sanctuary: votes 1 1 ")
        capture("heal",host)
        if not pair and os.getenv("COOP_CAPTURE"):
            resize(864)
            capture("heal-narrow")
            resize(1152)
        press("w",hold=.16,title=host)
        time.sleep(1.1)
        if not solo:
            # Movement is measured in game frames. A fixed wall-clock hold
            # can fall short of the room midpoint under software rendering.
            # A new sample is logged every 30 frames. Three intervals give
            # P2 at least 60 frames even if a sample is about to arrive.
            target=wait_for(room_frame,"Sanctuary frame sample",15)+90
            press("d" if pair else "Right",hold=.1,title=guest,during=lambda:
                  wait_for(lambda: room_frame()>=target,"P2 crossing Sanctuary",25))
            capture("team",guest)
            if os.getenv("COOP_TEST_ROOM_EDGE")=="1":
                def jump_left():
                    for _ in range(6):
                        press("w", hold=.13, title=host)
                        time.sleep(.48)
                    capture("edge",host)
                press("a", hold=.1, during=jump_left, title=host)
        visit = 2 if split else 1
        exit_line = f"sanctuary: portal visit {visit}, next fight 2"
        # Software rendering can make a fixed hold end just before the portal.
        # Release on the real exit, with a bounded wait if movement fails.
        press("d",hold=.1,title=host,during=lambda: wait_for(
            lambda: exit_line in session_log(root/"0"), "walk to portal", 25))
        logged(exit_line)
        logged(f"game {visit+2} fight 2/")
        wait_for(lambda: session_log(root/"0").count("slippi: online game starts")>=visit+2,
                 "second fight started", 60)
        if partner_run:
            battle(visit+2)
        else:
            time.sleep(6)
        capture("next",host)
        if os.getenv("COOP_TEST_PRO")=="1":
            wait_for(lambda: all(f"score: game {visit+2} " in session_log(root/s) for s in ("0","1")),
                     "second fight after the portal", 240)
    elif mode == "reselect":
        logged("online frame 180 wall")
        press("r", "e", "f", "p", hold=.5)
        logged("play: screen 6 ballot 0")
        capture("quit")
        press("f")
        import select
        if not select.select([process.stdout], [], [], 25)[0]:
            raise TimeoutError("relaunch after quit")
        launch = process.stdout.readline().strip()
        if not launch.startswith("Local co-op logs: "):
            raise ValueError(f"Missing new room after quit: {launch}")
        if "record: v" in session_log(root / "0"):
            raise ValueError("Quit awarded career credit")
        if desktop and desktop_mode!="classic":
            logged("journey: "+desktop_mode.title()+" seed 33811",10)
        previous = root
        root = Path(launch.split(": ", 1)[1])
        if previous == root:
            raise ValueError("Reused the interrupted room")
        print(launch, flush=True)
        wait_for(lambda: (root / "0/output").is_file() and "solo: P1" in session_log(root / "0"), "new window")
        if retain_pro:
            if ("Pro partner 17" not in session_log(root/"0")
                    or "pro ai: P2 plays pro 4 with yoshi_d18_" not in session_log(previous/"1")):
                raise ValueError("Reselect discarded the trained Yoshi partner")
        if retain_rules and "CPU level 8" not in session_log(root/"0"):
            raise ValueError("Reselect discarded the applied CPU level")
        if team_select:
            logged(r"\[frame 720\]")
            if "play: team event 3 accepted" in session_log(root/"0"):
                raise ValueError("Quit carried a coin into the fresh room")
            if desktop:
                check_display(window(host), "reopened roster")
            capture("reopened")
            # Anchor at the top edge, as on the first pick. A fixed
            # mid-screen hold can overshoot the portraits on re-entry.
            hover_portrait()
            press("d", hold=.28)
            press("f")
            logged(r"play: team event 3 accepted 1 coins [0-9]+ -1", 8)
            fresh=int(re.search(r"play: team event 3 accepted 1 coins (\d+)",session_log(root/"0"))[1])
            if fresh==team_fighters[0]:
                raise ValueError("Re-entry did not change fighter")
            capture("reselected")
            press("p")
            partner = 17 if retain_pro else 19 if retain_rules else 20
            kind = "human" if retain_pro else "cpu"
            logged(f"P1 human char {fresh} team 0 P2 {kind} char {partner} team 0", 60)
            if retain_rules:
                logged("classic: seed 33811 game 1 fight 1/7 stage 8 pair 2 20 level 3 hearts 2", 10)
            logged("online frame 120 wall")
            if retain_pro:
                if "pro ai: P2 plays pro 4 with yoshi_d18_" not in session_log(root/"1"):
                    raise ValueError("Reselected Yoshi is not using the trained pad")
                print("PASS Solo selected Pro with Rules and kept Yoshi through an interrupted room")
            if desktop and desktop_mode!="classic":
                logged("journey: "+desktop_mode.title()+" seed 33811",10)
            close_host()
            print("PASS new room after quit, fresh fighter, expected CPU and team, clean close")
            return
        # The adapter appears before graphics startup. Wait for the first
        # rendered lobby before testing a short tap on a cold software GPU.
        logged(r"\[frame 120\] gx sources")
        capture("reopened")
        press("d")
        capture("reselected")
        confirm()
        confirm()
        logged("P1 human char 3 team 0 P2 cpu char 20 team 0")
        test_select=False  # fresh room uses default colors
    elif mode == "clear":
        # Assisted final fight only. No earlier wins or career credit.
        logged("play: screen 4 ballot 0", 240)
        if os.getenv("COOP_TEST_CELEBRATION"):
            wait_for(lambda: session_log(root/"0").count("Last Heart live winner") >= 2, "both victory animations", 20)
            time.sleep(.8)
            capture("victory-motion")
            time.sleep(.4)
        capture("victory")
        press("q",hold=1.2,during=lambda: capture("victory-recap"))
        press("j")
        if os.getenv("COOP_CAPTURE"):
            resize(864)
            capture("victory-wait")
        if "play: retry after game" in session_log(root/"0"):
            raise ValueError("One player started a new Run")
        press("f")
        logged("classic: seed 33812 game 2 fight 1/7")
        wait_for(lambda: all((root/side/"Encounter-001.slp").exists() for side in ("0","1")), "victory replay")
        verify_pair(root,1,(0,0,300,300))
        for side in ("0","1"):
            log=session_log(root/side)
            if log.count("play: retry after game 1")!=1 or "record: v" in log:
                raise ValueError("Bad victory restart or unexpected credit")
        close_host()
        return
    elif mode == "encore":
        logged("play: screen 1 ballot 0")
        capture("encore")
        if os.getenv("COOP_CAPTURE"):
            logged("online frame 210 wall")
            capture("live-encore")
            resize(864)
            capture("narrow-encore")
            resize(1152)
        logged("play: screen 5 ballot 1")
        if os.getenv("COOP_TEST_LOSE"):
            wait_for(lambda: session_log(root/"0").count("Last Heart live defeat") >= 2, "defeat fighters", 20)
            time.sleep(1)
        capture("continue")
        def review():
            capture("recap")
            press("f","g","d")
        press("q", hold=1.4, during=review)
        if "play: continue fight 7" in session_log(root/"0"):
            raise ValueError("The recap confirmed a continue")
        press("f")
        capture("continue-wait")
        press("g")
        press("j")
        if "play: continue fight 7" in session_log(root/"0"):
            raise ValueError("P1 withdrawal did not block a continue")
        capture("continue-p2-ready")
        press("f")
        if os.getenv("COOP_CAPTURE"):
            wait_for(lambda: "online frame 210 wall" in session_log(root/"0").partition("play: continue fight 7")[2]
                     or "play: screen 5 ballot 2" in session_log(root/"0"), "retry",120)
            capture("retry-encore")
        logged("play: screen 5 ballot 2")
        capture("results")
        if os.getenv("COOP_CAPTURE"):
            resize(864)
            capture("results-narrow")
            resize(1152)
        press("o", hold=1.4, during=lambda: capture("retry-recap"))
        for seat in ("0", "1"):
            folder = root / seat
            log = session_log(folder)
            if ("play: continue fight 7 after game 1" not in log or "record: v" in log or
                    log.count("fight 7/7 stage 32 pair 12 9 level 9") != 2 or
                    log.count("desyncs 0 result completed") != 2):
                raise ValueError(f"Unexpected Encore results on seat {seat}")
            for game in (1, 2):
                data = (folder/f"Encounter-{game:03}.slp").read_bytes()
                if replay_setup(data) != (32, 12, 9, 9, 9):
                    raise ValueError("Unexpected Encore opponents or stage")
        for game in (1, 2):
            verify_pair(root, game, (0, 0, 0, 0), stocks=(1, 1, 2, 1))
        from full_classic import verify_finales
        verify_finales(root,7,(12,9),(2,1))
    elif solo:
        logged("online frame 120 wall")
        press("a", hold=1.2)
        # The CPU partner may have to finish a long fight alone on a software GPU.
        logged("play: screen [35]", seconds=360)
        if mode == "setup":
            capture("outcome")
        horizontal = verify_pair(root, 1, (0, 0, 0, 0))
        if not any(x < -.5 and port == 0 for (_,port),x in horizontal.items()):
            raise ValueError("Missing live P1 movement")
        for seat in ("0", "1"):
            folder = root / seat
            log = session_log(folder)
            player, partner = (3, 19) if mode == "setup" else (2, 20)
            if f"P1 human char {player} team {team} P2 cpu char {partner} team {team}" not in log:
                raise ValueError("Expected the selected team and CPU partner")
            data = (folder / "Encounter-001.slp").read_bytes()
            if mode == "setup":
                pos = game_start(data)
                if (f"lineup: Themed goals {goals} finale {finale}" not in log or data[pos+0x65+0x24+15] != 8 or "20XX CPUs off" not in log or
                    data[pos+0x10] != 1 or data[pos+0x25:pos+0x2d].hex() != "fffffff88012608f" or
                    "classic: seed 33811 game 1 fight 1/13" not in log):
                    raise ValueError("Selected rules missing from match")
            states = frames(data)
            # A moving P2 with no manual input must be active in the match.
            if len({s.x for (f, port),s in states.items() if port==1 and f>0}) < 20:
                raise ValueError("Inactive CPU teammate")
        confirm()
        logged("classic: seed 33811 game 2 ")
    elif practice:
        if pair:
            logged("Clean Sweep enabled")
        logged("play: screen 3 ballot 1")
        if classic and not pair:
            capture("sanctuary")
            # Neither a move nor a confirm behind the roster should leak
            # through to the split vote below.
            press("w", "d", "f", hold=.5, during=lambda: capture("hall"))
        if classic:
            # Guest inspects the map while pressing a confirm behind it.
            # The subsequent split proves that confirm did not become a vote.
            def browse():
                capture("route", guest)
                press("d" if pair else "Right", "f" if pair else "j", title=guest)
                capture("route-third", guest)
                press("s" if pair else "Down", title=guest)
                capture("route-final", guest)
                if pair:
                    capture("peer-rest", host)
            press("h" if pair else "l", title=guest, hold=.4, during=browse)
        press("d" if pair else "Right",title=guest)
        confirm()
        logged("play: screen 3 ballot 2")
        if classic and not pair:
            capture("revote")
        press("d",title=host)
        confirm()
        if classic:
            logged("play: screen 5 ballot 2")
            if os.getenv("COOP_CAPTURE"):
                press("q" if pair else "o",title=guest,hold=.5,during=lambda: capture("goal-recap",guest))
            verify_pair(root, 1, (0, 0, 300, 300))
            verify_pair(root, 2, (0, 8, 0, 0))
            confirm()
            logged("coop: confirmed game 3 with peer" if pair else "score: game 3 ")
            verify_pair(root, 3, (0, 0, 0, 0))
        else:
            logged("play: screen [45]")
            print(check(root, "duo"), flush=True)
            confirm()
            logged("coop: game 3 port 1")
            verify_pair(root, 3, (0, 0, 300, 300))
            for seat in ("0", "1"):
                log = session_log(root / seat)
                if "play: retry after game 2" not in log or "setup match arena:ARENA#0:2 stage 28" not in log:
                    raise ValueError("Retry failed to return to the first fight")
    else:
        logged("online frame 120 wall")
        attacks = native and os.getenv("COOP_TEST_BATTLE_INPUTS")=="1"
        if attacks:
            from journey_window import play_battle, verify_paired_controls
            play_battle("classic: seed 33811 game 1 ",1,lambda:session_log(root/"0"),
                        wait_for,press,capture,False,from_left=not team_select,windows=(host,guest))
            logged("coop: confirmed game 1 with peer")
        elif native:
            for _ in range(2):
                press("a", title=host, hold=2 if team_select else .45)
                press("d", title=guest, hold=2 if team_select else .45)
        else:
            press("a", "Right", hold=4)
        if not attacks:
            logged("play: screen [35]")
        if native and classic:
            capture("host-outcome",host)
            capture("guest-outcome",guest)
        horizontal = verify_pair(root, 1, (0, 0, 0, 0))
        for seat in ("0", "1"):
            log = session_log(root / seat)
            a,b=team_fighters if team_select else (2,21)
            if f"P1 human char {a} team {team} P2 human char {b} team {team}" not in log:
                raise ValueError("Lost player two's fighter choice")
        opposite = sum(x < -.5 and horizontal.get((f, 1), 0) > .5
                       for (f, port), x in horizontal.items() if port == 0)
        if attacks:
            for seat in ("0","1"):
                x, y, marks = {}, {}, {}
                battle = frames((root/seat/"Encounter-001.slp").read_bytes(),y,horizontal=x,bookends=marks)
                verify_paired_controls(x,y,marks,from_left=battle[min(battle)].x<0)
            print("PASS live movement and independent C-stick attacks on both player ports")
        elif native:
            for player, sign in enumerate((-1, 1)):
                moved = sum(sign*x > .5 for (frame, port), x in horizontal.items() if port == player and frame > 0)
                if not moved:
                    raise ValueError(f"Missing live movement from seat {player}")
                print(f"Seat {player} moved on {moved} frames")
        elif not opposite:
            raise ValueError("Missing simultaneous independent movement")
        else:
            print(f"Opposite directions recorded on {opposite} frames")
    retry=os.getenv("COOP_TEST_GOAL_RETRY")=="1"
    if retry:
        logged("play: screen 5 ballot 1")
        verify_classic(root,1)
        from native_run import review_retry
        review_retry(root,press,capture,host,guest,0,"open-goal")
        logged("play: continue fight 1 after game 1")
        logged("classic: seed 33811 game 2 fight 1/13")
        wait_for(lambda: "online frame 120 wall" in session_log(root/"0").partition(
            "classic: seed 33811 game 2 fight 1/13")[2], "retry clock", 120)
        capture("retry-clock",host)
        press("a",title=host,hold=3 if team_select else 1.1)
        press("d",title=guest,hold=3 if team_select else 1.1)
        logged("play: screen 5 ballot 2")
        capture("last-wipe",host)
        press("q",title=guest,hold=.4,during=lambda: capture("unfinished-goal",guest))
    games = 2 if mode == "encore" or retry else 3 if practice else 1
    if journey:
        games=scenes
    if pair:
        rooms = ()
        if full_run or journey:
            games, rooms = scenes, visits
        elif milestone:
            games, rooms = 5, (2,4)
        elif walking:
            games, rooms = visit+2, range(2,visit+2)
        logged(f"coop: confirmed game {games} with peer")
        verify_confirmations(root, games, rooms)
        if full_run and not journey:
            verify_scores(root,games,classic=True,visits=True)
            native_run.verify(root,games,rooms,verify_pair,rematch,ai=run_ai)
        elif milestone:
            from full_classic import verify_native_milestone
            verify_native_milestone(root,verify_pair)
            verify_scores(root,games,classic=True,visits=True)
        elif walking and not journey:
            verify_pair(root, 1, (0, 0, 300, 300))
            verify_pair(root, games, (0, opening_damage(root)[1], 0, 0))
    if test_select:
        verify_selection(root, mode, team, team_fighters if team_select else None)
    if retry:
        verify_goal_retry(root)
        if team_select:
            verify_selection(root, mode, team, team_fighters, game=2)
    elif desktop:
        for side in ("0","1"):
            logged_first="classic: seed 33811 game 1 fight 1/7 stage 28 pair 2 20 level 1 hearts 2"
            if logged_first not in session_log(root/side):
                raise ValueError("First run desktop route mismatch")
            if desktop_mode!="classic" and f"journey: {desktop_mode.title()} seed 33811" not in session_log(root/side):
                raise ValueError("Desktop campaign did not reach both seats")
    elif classic and not walking and mode not in (*RUNS,"milestone"):
        verify_classic(root, games)
        if mode=="native-live" and os.getenv("COOP_TEST_PRO")=="1":
            reaction = 20 if os.getenv("COOP_TEST_ADAPTIVE")=="1" else 18
            verify_models(root,1,{2:(0,2,"fox"),3:(1,20,"falco")},reaction=reaction)
    if not walking and mode not in ("reselect",*RUNS,"milestone"):
        verify_scores(root, games, classic=classic)
    close_host()
    if walking and not milestone and not full_run and not journey:
        verify_portal(root, solo, split)
        if partner_run:
            verify_partner_run(root,verify_pair)
        elif os.getenv("COOP_TEST_PRO")=="1":
            # Native and paired Classic use the Hard 13-fight opener.
            reaction = 20 if os.getenv("COOP_TEST_ADAPTIVE")=="1" else 18
            extra = int(os.getenv("COOP_TEST_PLUS","0"))
            verify_scores(root,games,classic=True,visits=True)
            expected = []
            for scene,ports in zip((1,games),native_rivals(extra),strict=True):
                check_trained_seats(root,scene,ports,reaction,local_attacks=False)
                if ports:
                    expected.append(str(scene))
            verify_pair(root,1,(0,0,300,300))
            verify_pair(root,games,(0,opening_damage(root)[1],0,0))
            for seat in ("0","1"):
                log=session_log(root/seat)
                piloted = re.findall(r"^pilots: game (\d+) ",log,re.M)
                if piloted!=expected or log.count("desyncs 0 result completed")!=games:
                    raise ValueError("A model leaked into Sanctuary or a later CPU team")
        if sweep=="skip" and any("Clean Sweep enabled" in session_log(root/s) for s in ("0","1")):
            raise ValueError("One vote enabled Clean Sweep")
    if profile:
        from arena_network import verify, rollback_evidence
        if native:
            queue("after.json")
        # Wine's game-to-relay UDP also crosses the impaired loopback.
        print(verify(root, profile, matches=games, legs=4 if wine else 2))
        logs = [session_log(root / seat) for seat in ("0", "1")]
        print(rollback_evidence(logs, games))
        if walking:
            room_logs = ["\n".join(line for i,line in enumerate(re.findall(r"netplay summary: .*", log),1)
                                   if i in rooms) for log in logs]
            print("Inside Sanctuary", rollback_evidence(room_logs, len(rooms)))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("mode", choices=["audio", "game-select", "early-forge", "fight-captain", "fight-solo", "fight-couch", "milestone", *RUNS, "encore", "clear", "play", "solo", "setup", "reselect", "practice", "pair-practice", "native", "native-live"])
    parser.add_argument("--link", choices=["regional", "rough"], default="")
    args = parser.parse_args()
    mode = args.mode
    switch_mode = os.getenv("COOP_TEST_SWITCH")=="1"
    if switch_mode and (mode not in ("setup","fight-solo","fight-couch") or os.getenv("MODE","classic")!="classic" or
                        any(os.getenv(k)=="1" for k in ("COOP_TEST_PRO","COOP_TEST_ADAPTIVE","COOP_TEST_RULE_HINTS")) or
                        os.getenv("COOP_TEST_PLUS")):
        parser.error("Use the standard setup, fight-solo or fight-couch fixture to change play mode")
    if mode=="pro-solo":
        os.environ.update(COOP_TEST_CLASSIC="1",SANCTUARY="walk")
    if os.getenv("COOP_TEST_BATTLE_INPUTS")=="1":
        if mode=="native-live":
            os.environ["COOP_TEST_CLASSIC"]="1"
        elif mode not in ("fight-solo","fight-couch"):
            parser.error("Use fight-solo, fight-couch or native-live for attacking inputs")
    plus = os.getenv("COOP_TEST_PLUS")
    if plus:
        opener = plus in ("112","1055") and (mode in ("fight-solo","fight-couch","native") or
                                             mode=="solo" and os.getenv("COOP_TEST_MAP_LENGTH"))
        if not (opener or plus=="544" and mode=="native"):
            parser.error("Use Plus opener 112 or 1055, or 544 for a native second fight")
        os.environ.update(COOP_TEST_PRO="1",COOP_TEST_CLASSIC="1",SANCTUARY="walk")
        if mode=="fight-solo":
            os.environ["COOP_TEST_PARTNER"]="1"
    adaptive = os.getenv("COOP_TEST_ADAPTIVE")=="1"
    if adaptive:
        os.environ.update(COOP_TEST_PRO="1", AI="adaptive")
    if os.getenv("COOP_TEST_COUCH_GUIDE")=="1":
        if mode!="practice" or any(os.getenv(k)=="1" for k in (
                "COOP_TEST_WALK_SPLIT","COOP_TEST_CROUCH_PICKUP","COOP_TEST_AIR_PICKUP")):
            parser.error("Use couch Practice with a standing pickup to check both guides")
        os.environ.update(COOP_TEST_CLASSIC="1",SANCTUARY="walk",COOP_TEST_STATS="1")
    # Existing scripts exercise the fallback ballot. The walk script drives
    # a real Classic launch with no room override unless one was requested.
    if os.getenv("COOP_TEST_NATIVE_REMATCH") == "1":
        if os.getenv("COOP_TEST_JOURNEY"):
            parser.error("The paired Boss Duo rematch fixture requires Classic")
        os.environ["COOP_TEST_NATIVE_RUN"]="1"
    if os.getenv("COOP_TEST_NATIVE_RUN") == "1":
        if mode!="native" or any(os.getenv(k) for k in
                ("COOP_TEST_MILESTONE","COOP_TEST_DOUBLES","COOP_TEST_RULES","COOP_TEST_TEAMWORK",
                 "COOP_TEST_WALK_SPLIT","COOP_TEST_BOSS","COOP_LATE_RETRY","COOP_TEST_GOAL_RETRY")):
            parser.error("The full Run requires plain native Practice")
        os.environ.update(COOP_TEST_CLASSIC="1",SANCTUARY="walk")
    if os.getenv("COOP_TEST_MILESTONE") == "1":
        if mode != "native" or any(os.getenv(k)=="1" for k in
                ("COOP_TEST_RULES","COOP_TEST_TEAMWORK","COOP_TEST_WALK_SPLIT","COOP_LATE_RETRY")):
            parser.error("The milestone check needs native Practice without other rule fixtures")
        os.environ.update(COOP_TEST_CLASSIC="1",SANCTUARY="walk")
    if os.getenv("COOP_TEST_DEFAULT_ROOM") == "1":
        if mode!="practice" or os.getenv("COOP_TEST_CLASSIC")!="1" or "SANCTUARY" in os.environ:
            parser.error("Default room check needs Classic practice with no SANCTUARY override")
    else:
        os.environ.setdefault("SANCTUARY", "menu")
    if os.getenv("COOP_TEST_BOSS")=="1" and not os.getenv("COOP_TEST_DOUBLES"):
        parser.error("Use COOP_TEST_DOUBLES=1 to check the Boss Duo selection in the lobby")
    if os.getenv("COOP_TEST_DOUBLES")=="split" and (mode!="native" or os.getenv("COOP_TEST_WALK_SPLIT")=="1"):
        parser.error("Split KOs tests the missed bonus with one portal visit in native Practice")
    if os.getenv("COOP_TEST_DOUBLES") and (
            os.getenv("COOP_TEST_DOUBLES") not in ("1","split") or
            mode not in ("setup","native") or os.getenv("SANCTUARY")!="walk" or
            (mode=="native" and os.getenv("COOP_TEST_CLASSIC")!="1") or
            any(os.getenv(k)=="1" for k in ("COOP_TEST_MILESTONE","COOP_TEST_TEAMWORK","COOP_TEST_RULES"))):
        parser.error("Doubles requires Solo setup or native Classic Practice with the walking room")
    if os.getenv("COOP_TEST_SWEEP")=="skip" and (
            mode!="native" or os.getenv("SANCTUARY")!="walk" or os.getenv("COOP_TEST_CLASSIC")!="1"
            or os.getenv("COOP_TEST_MILESTONE")=="1"):
        parser.error("Use a native Classic walking rehearsal to check declining Clean Sweep")
    if os.getenv("COOP_TEST_GOAL_RETRY")=="1" and os.getenv("COOP_TEST_RULES")!="1":
        parser.error("Retry check needs the Hard native-live rules fixture")
    if os.getenv("COOP_TEST_RULES") == "1" and (mode != "native-live" or os.getenv("COOP_TEST_CLASSIC") != "1"):
        parser.error("Custom rules test requires COOP_TEST_CLASSIC=1 and native-live")
    if args.link and mode != "pair-practice":
        parser.error("--link requires pair-practice")
    command = ["xvfb-run", "-a", "-s", "-screen 0 1280x720x24 -nolisten tcp",
               "bash", "-ec", 'echo "$DISPLAY $XAUTHORITY"; exec make -s "$1"', "bash", mode]
    journey=os.getenv("COOP_TEST_JOURNEY")
    if journey:
        longer=(journey,mode) in (("adventure","standard"),("roguelike","extended"))
        review=(mode=="native-live" and os.getenv("SELECT") in ("native","doubles") and
                os.getenv("COOP_TEST_SELECT_LEAVE")=="1" and os.getenv("COOP_TEST_ROSTER_RULES")=="1")
        if journey not in ("adventure","roguelike") or not (mode in ("boss-solo","boss-easy","native") or longer or review):
            parser.error("Use a Solo, couch, native or invite review fixture, standard Adventure or extended Roguelike")
        os.environ.update(COOP_TEST_CLASSIC="1",MODE=journey,SANCTUARY="walk")
    if mode in RUNS or os.getenv("COOP_TEST_LIVE_RUN")=="1":
        from journey_window import run_command
        try:
            launch_run=run_command(mode,journey)
        except ValueError as exc:
            parser.error(str(exc))
    if os.getenv("COOP_TEST_RULE_HINTS")=="1" and (
            mode not in ("solo","reselect") or os.getenv("COOP_TEST_FULLSCREEN")=="1"):
        parser.error("Use the windowed Solo grid or reselect roster to check Rules hints")
    pro_fork=os.getenv("COOP_TEST_PRO_FORK")
    if pro_fork:
        if (mode!="solo" or pro_fork not in ("spring","trial") or journey or
                os.getenv("SELECT") in ("native","doubles") or os.getenv("FIGHT") or
                any(os.getenv(key) for key in ("COOP_TEST_DESKTOP","COOP_TEST_MAP_LENGTH","COOP_TEST_PARTNER"))):
            parser.error("Use spring or trial with the Solo grid and the complete Adventure route")
    if os.getenv("COOP_TEST_PARTNER_HEART")=="1":
        os.environ["COOP_TEST_PLAYER_ROUTE"]="1"
    if os.getenv("COOP_TEST_PLAYER_ROUTE")=="1":
        if (mode not in ("reselect","play") or os.getenv("COOP_TEST_DESKTOP")!="1" or
            os.getenv("COOP_TEST_MODE") not in ("adventure","roguelike") or
            os.getenv("COOP_TEST_KEEP_RULES")=="1" or os.getenv("COOP_TEST_MAP_LENGTH")):
            parser.error("Use the Adventure or Roguelike desktop roster on its First run preset")
        os.environ.update(SANCTUARY="walk")
    length=os.getenv("COOP_TEST_MAP_LENGTH")
    if length:
        if mode!="solo" or length not in ("7","13","25") or journey:
            parser.error("Use solo with an available map length")
        os.environ.update(COOP_TEST_SCOUT="1")
        if adaptive:
            os.environ["AI"]="competitive"
        command[-3:]=['echo "$DISPLAY $XAUTHORITY"; exec make -s solo LENGTH='+length+
                      ' DIFFICULTY=hard SEED=33811 LINEUP=themed GOALS=doubles FINALE=boss']
    elif os.getenv("COOP_TEST_DESKTOP") == "1":
        if mode not in ("reselect","play"):
            parser.error("Use reselect for Solo or play for couch Classic with the desktop menu")
        os.environ.update(SELECT="doubles", COOP_TEST_CLASSIC="1")
        start = "bash tools/desktop/test-fullscreen.sh" if os.getenv("COOP_TEST_FULLSCREEN")=="1" else "tools/desktop/launch"
        command[-3:]=['echo "$DISPLAY $XAUTHORITY"; exec ' + start]
    elif mode == "audio":
        os.environ["COOP_TEST_AUDIO"] = "1"
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s solo PARTNER=cpu ROUTE=first']
    elif pro_fork:
        os.environ.update(SANCTUARY="walk",COOP_TEST_CLASSIC="1")
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s solo MODE=adventure ROUTE=first SEED=1092 AI=adaptive+ PARTNER=pro']
    elif mode == "early-forge":
        os.environ.update(SANCTUARY="walk",COOP_TEST_CLASSIC="1")
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s solo PARTNER=cpu MODE=roguelike ROUTE=first SEED=1']
    elif mode == "fight-captain":
        os.environ["COOP_TEST_AUDIO"] = "1"
        launch = captain_practice(os.getenv("ROUTE","")).launch
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s '+launch]
    elif mode == "game-select":
        os.environ["COOP_TEST_AUDIO"] = "1"
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s solo PARTNER=cpu SELECT=native ROUTE=boss FIGHT=final']
    elif mode in ("fight-solo", "fight-couch"):
        launch = "solo ROUTE=boss FIGHT=final" if mode=="fight-solo" else "classic ROUTE=doubles FIGHT=9"
        if switch_mode:
            launch=launch.split(" FIGHT=")[0]
        partner = os.getenv("COOP_TEST_PARTNER")=="1" and mode=="fight-solo"
        if os.getenv("COOP_TEST_PRO")=="1":
            if mode=="fight-couch" or partner:
                launch = ("solo" if partner else "classic")+" ROUTE=first FIGHT=1"
            launch += " AI=adaptive" if adaptive else " AI=pro"
            if plus:
                launch += "+ SEED="+plus
        if partner:
            launch += " PARTNER=pro"
        elif mode == "fight-solo":
            launch += " PARTNER=cpu"
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s '+launch]
    elif mode == "milestone":
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s classic LENGTH=7 DIFFICULTY=easy '
                        'SEED=1 PRACTICE=1 LINEUP=themed GOALS=classic STAGES=curated AI=competitive '
                        'ITEMS=off SANCTUARY=walk COOP_FULL_REHEARSAL=1']
    elif mode in RUNS:
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec '+launch_run]
    elif mode == "clear":
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s classic LENGTH=7 DIFFICULTY=easy '
                        'SEED=33811 PRACTICE=1 FINALE=elite COOP_FINALE_REHEARSAL=1 COOP_FULL_REHEARSAL=1']
    elif mode == "encore":
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s classic LENGTH=7 DIFFICULTY=hard '
                        'SEED=33811 PRACTICE=1 FINALE=encore COOP_FINALE_REHEARSAL=1']
    elif mode=="solo" and os.getenv("COOP_TEST_PARTNER")=="1":
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s solo ROUTE=first PARTNER=pro AI=vanilla SANCTUARY=walk']
    elif mode in ("solo", "setup", "reselect"):
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s solo PARTNER=cpu LENGTH=7 DIFFICULTY=easy SEED=33811']
        if switch_mode:
            command[-1]+=" FIGHT=1"
    elif os.getenv("COOP_TEST_CLASSIC") == "1" and not mode.startswith("native"):
        if mode not in ("practice", "play"):
            parser.error("Classic tests support play, practice and native modes")
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec make -s classic DIFFICULTY=hard SEED=33811 LENGTH=13 PRACTICE="$1"',
                        "bash", "1" if mode == "practice" else "0"]
    if os.getenv("COOP_TEST_TEAMWORK") == "1":
        if os.getenv("COOP_TEST_CLASSIC") != "1" or mode not in ("practice", "native"):
            parser.error("Teamwork rehearsal requires Classic practice or native")
        if mode == "practice":
            command[-3] += " GOALS=teamwork"
    if mode.startswith("native"):
        command[-3:] = ['echo "$DISPLAY $XAUTHORITY"; exec .local/remote-env/bin/python -m native.check "$1"', "bash", mode]
    # Legacy window scripts drive the Grid by key position unless explicitly testing CSS.
    os.environ.setdefault("SELECT", "grid")
    # xvfb-run owns a private process group. Unwind the cleanup block on a
    # cancelled rehearsal as well as on normal Python failures.
    def cancelled(signum, frame):
        raise SystemExit(128 + signum)

    signal.signal(signal.SIGTERM, cancelled)
    with subprocess.Popen(command, text=True, stdout=subprocess.PIPE, start_new_session=True,
                          env=dict(os.environ, COOP_VIRTUAL="1", COOP_LINK=args.link)) as child:
        try:
            exercise(child, mode, os.environ.get("NATIVE_PROFILE", "regional") if mode.startswith("native") else args.link)
        finally:
            if child.poll() is None:
                os.killpg(child.pid, signal.SIGTERM)
    print(f"PASS {mode} window")
