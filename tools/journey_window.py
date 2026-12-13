"""Test only. Drive two private clients using window input and audit both recordings."""
import os
import re
import time
from dataclasses import replace

from arena_replay import frames, session_log
from classic_opener import setup
from full_classic import (RUNS, audit_battle, check_team_slots, eligible, verify_survivors,
                          verify_results, verify_room_music)

# The three alternate encounters on the 33811 short route.
TRIALS = {2:(3,11,0,2), 4:(28,17,24,4), 6:(8,8,7,7)}
GOALS = {1:"Fast Friends", 2:"Cover Me", 4:"Stand Together", 5:"Cover Me", 6:"Stand Together"}


def exercise_journey(root, mode, wait_for, press, confirm, capture, resize, compare, solo, host, guest):
    native=host is not None
    fixture=RUNS["boss-solo" if solo else "boss-easy"]
    if not native and os.environ.get("COOP_TEST_ELITE")=="1":
        fixture=replace(fixture,finale="Elite")
    roads={2:int(not solo),4:int(solo),6:int(not solo)}
    route=tuple(TRIALS[n] if roads.get(n) else f for n,f in enumerate(fixture.route,1))
    fixture=replace(fixture,route=route)
    seats=("0","1")
    rooms=[]
    scene=fight=ballot=1
    hearts=fixture.hearts
    damage=(0,0)
    losses=earned=0

    def log(s="0"):
        return session_log(root/s)

    def wait(pattern, count=1, both=False):
        def found():
            for s in (seats if both else ("0",)):
                history=log(s)
                if "coop: interrupted" in history or "journey: choice evidence mismatch" in history:
                    raise ValueError(f"Interrupted on seat {s}")
                if len(re.findall(pattern,history))<count:
                    return False
            return True
        wait_for(found, pattern, 360 if native else 150)

    def record(s="0"):
        return (root/s/f"Encounter-{scene:03}.slp").read_bytes()

    def settled():
        wait_for(lambda: all((root/s/f"Encounter-{scene:03}.slp").is_file() for s in seats),"both replays")
        time.sleep(.5)

    def move(right=True):
        press("d" if right else "a",title=host)
        if not solo:
            press(("d" if right else "a") if native else ("Right" if right else "Left"),title=guest)

    def decision(step, pick, label, split=False):
        nonlocal ballot
        wait(f"play: screen 7 ballot {ballot}\\b",both=native)
        time.sleep(.65)
        capture(label,host)
        if not native and (fight==1 or step!=1) and os.getenv("COOP_CAPTURE"):
            resize(864)
            capture(label+"-narrow")
            resize(1152)
        if split:
            press("d",title=host)
            press("f",title=host)
            capture(label+"-locked",guest)
            press("f" if native else "j",title=guest)
            wait(f"journey: step {step} ballot {ballot} split ",both=True)
            ballot+=1
            wait(f"play: screen 7 ballot {ballot}\\b",both=native)
            time.sleep(.5)
            capture(label+"-split",host)
        if pick:
            move(pick==1)
        capture(label+"-choice",guest)
        confirm()
        wait(f"journey: step {step} ballot {ballot} agreed pick {pick} ",both=True)
        ballot+=1

    while True:
        wait(rf"classic: seed 33811 game {scene} fight {fight}/7 .* hearts {hearts}\b",both=True)
        print(f"{mode} / scene {scene} / fight {fight} / opening {damage} / Hearts {hearts}",flush=True)
        if fight in (2,7):
            wait_for(lambda: re.search(rf"classic: seed 33811 game {scene} .*?(?:online frame 180 wall|score: game {scene} )",log(),re.S),
                     "battle action",150)
            if f"score: game {scene} " not in log():
                capture(f"battle-{scene}",host)
        wait(rf"score: game {scene} ",both=True)
        settled()
        if native and fight==2:
            for s in seats:
                stage,a,b,lv1,lv2=setup(record(s))
                expected=route[1]
                if stage!=expected[0] or sorted((a,b))!=sorted(expected[1:3]) or (lv1,lv2)!=(expected[3],)*2:
                    raise ValueError("Windows pair started the wrong branch")
            compare(root,scene,(*damage,0,0))
            break
        audit_battle(root,scene,fight,damage,compare,fixture)
        battle=frames(record())
        result=verify_survivors(log(),scene,battle)
        if result==(None,None):
            losses+=1
            if losses>5:
                raise ValueError("Exceeded the test retry budget")
            wait(f"play: screen 5 ballot {scene-len(rooms)}")
            capture(f"continue-{scene}",host)
            confirm()
            wait(f"play: continue fight {fight} after game {scene-len(rooms)}",both=True)
            scene+=1
            damage=(0,0)
            continue
        if fight==fixture.length:
            wait("play: screen 4 ballot")
            time.sleep(.5)
            capture("victory")
            press("q",hold=.5,during=lambda: capture("review"))
            verify_results(log(),losses,True)
            break

        goal=GOALS.get(fight) if roads.get(fight,1) else None
        if goal:
            met=eligible(goal,damage,result,max(battle)[0]+133)
            earned+=int(met)
            hearts+=int(met)
            verdict="earned" if met else "missed"
            wait(rf"challenge: game {scene} {goal} {verdict} hearts {hearts} total {earned}\b",both=True)
        pending=tuple(d if d is not None else 100 for d in result)
        if fight+1 in roads:
            road=roads[fight+1]
            decision(1,road,f"fork-{fight+1}",split=not solo and fight==1)
            if road==0:
                pending=tuple(max(0,d-20) for d in pending)
            stage,a,b,lv=route[fight]
            wait(rf"agreed pick {road} fight {fight+1} stage {stage} CPUs {a} {b} level {lv} goal \d+ damage {pending[0]} {pending[1]} hearts {hearts}\b",both=True)
        scene+=1
        rooms.append(scene)
        visit=len(rooms)
        wait(f"sanctuary: visit {visit} before fight {fight+1} hearts {hearts}",both=True)
        wait("sanctuary: movement ready",visit,both=True)
        time.sleep(1)
        if fight==1:
            capture("sanctuary",host)

            def browse():
                press("d",title=host)
                capture("chosen-path",host)
                if not native and os.getenv("COOP_CAPTURE"):
                    resize(864)
                    capture("chosen-path-narrow")
                    resize(1152)
            press("q",title=host,hold=.5,during=browse)
        if hearts:
            matches=log().count("sanctuary: votes 1 1 ")
            confirm()
            wait("sanctuary: votes 1 1 ",matches+1,both=True)
            damage=(0,pending[1])
            hearts-=1
        else:
            damage=pending
        press("d",hold=2.2,title=host)
        wait(f"sanctuary: portal visit {visit}, next fight {fight+1}",both=True)
        wait("coop: next A ",visit,both=True)
        settled()
        for s in seats:
            last=re.findall(r"coop: next A (\d+) B (\d+) hearts (\d+)",log(s))[-1]
            if tuple(map(int,last))!=(*damage,hearts) or setup(record(s))[0]!=85:
                raise ValueError(f"Incorrect portal receipt on seat {s}")
            check_team_slots(record(s),solo=solo)
        compare(root,scene,pending,stocks=(1,1))
        ballot+=1
        scene+=1
        fight+=1

    if os.getenv("COOP_TEST_AUDIO")=="1":
        verify_room_music(log(),len(rooms))
    for s in seats:
        if any(x in log(s) for x in ("record: v","trophies: first","coop: interrupted","chat: keyboard line opened")):
            raise ValueError("Unwanted credit, chat or disconnect")
    if (root/"career").exists():
        raise ValueError("Campaign registered a Classic career")
    print(f"Verified {fight} fights, {losses} continues, {len(rooms)} rooms and {earned} goals through the last Rest",flush=True)
    return scene,rooms
