"""Drive and audit an isolated assisted Classic. Never registers a career."""
import re
import time
from arena_replay import frames, session_log
from classic_opener import game_start, setup


# From build/rehearse --route 7-hard-33811-curated-progressive-curated-themed-teamwork-encore
EXPECTED=((28,2,20,5),(8,6,1,5),(31,4,15,7),(3,14,13,7),
          (31,16,21,7),(3,18,19,9),(32,12,9,9))


def audit_battle(root, scene, fight, damage, compare):
    for seat in ("0", "1"):
        folder = root/seat
        data = (folder/f"Encounter-{scene:03}.slp").read_bytes()
        log = session_log(folder)
        plan = re.search(rf"classic: seed 33811 game {scene} fight {fight}/7 stage (\d+) pair (\d+) (\d+) level (\d+)", log)
        if not plan:
            raise ValueError(f"Missing fight {fight} plan on seat {seat}")
        stage, a, b, level = map(int, plan.groups())
        actual, left, right, lv1, lv2 = setup(data)
        if actual!=stage or sorted((a,b))!=sorted((left,right)) or (lv1,lv2)!=(level,level):
            raise ValueError(f"Wrong stage or opponents for fight {fight}")
        if (stage,a,b,level)!=EXPECTED[fight-1] or "lineup: Themed goals Teamwork finale Encore" not in log:
            raise ValueError("The seeded lineup, settings or difficulty changed")
        info=game_start(data)+5
        if data[info+11]!=1 or data[info+0x20:info+0x28].hex()!="fffffff88012608f":
            raise ValueError("Lost curated items")
        if (fight==1 and "20XX CPUs off" not in log) or (fight==7 and "20XX CPUs on" not in log):
            raise ValueError("Missing Progressive CPU transition")
        if "record: v" in log or (folder.parent/"career").exists():
            raise ValueError("Practice was credited")
    stocks = (1,1,1+int(fight==7 and left==a),1+int(fight==7 and right==a))
    compare(root, scene, (*damage,300,300), stocks=stocks)


def exercise_milestone(root, wait_for, press, capture, resize, compare):
    """Use the real portal twice. Seed 1 combines a themed duo and a timed goal."""
    def log():
        return session_log(root/"0")

    for visit in (1, 2):
        wait_for(lambda: log().count("sanctuary: movement ready") >= visit or
                 "play: screen 5 ballot" in log(), f"Rest {visit}", 150)
        if "play: screen 5 ballot" in log():
            raise ValueError("Assisted team fell before the milestone")
        time.sleep(.8)
        capture(f"wide-{visit}")
        if visit == 1:
            # Both fighters survived the opener at zero. Preview a wasted
            # Heart, then withdraw both votes before touching the portal.
            press("f")
            press("j")
            wait_for(lambda: "sanctuary: votes 1 1 " in log(), "agreement")
            time.sleep(.5)
            capture("already-full")
            press("g")
            press("k")
            wait_for(lambda: "sanctuary: votes 0 0 " in log(), "both withdraw")
            time.sleep(.8)
        if visit == 2:
            resize(864)
            capture("narrow-2")
            resize(1152)
            press("o",during=lambda: press("Right",during=lambda: capture("map-2")))
        press("d",hold=2.6)
        wait_for(lambda: f"sanctuary: portal visit {visit}, next fight {visit+1}" in log(), "portal")
    wait_for(lambda: "challenge: game 5 Quick Clear " in log(), "third challenge", 150)
    wait_for(lambda: all((root/s/"Encounter-005.slp").exists() for s in ("0","1")), "third replay")
    for seat in ("0","1"):
        folder = root/seat
        history = session_log(folder)
        if ("themed: game 5 Across Time level 3" not in history or
                "challenge: game 5 Quick Clear earned hearts 3 total 1" not in history or
                "record: v" in history):
            raise ValueError("Missing themed bonus encounter or unexpected career credit")
        stage,a,b,x,y = setup((folder/"Encounter-005.slp").read_bytes())
        if (stage,sorted((a,b)),x,y)!=(31,[6,21],3,3):
            raise ValueError("Expected Link and Young Link on Battlefield")
    carry = re.findall(r"coop: next A (\d+) B (\d+) hearts 2", log())
    if len(carry)!=2:
        raise ValueError("Expected two saves before the bonus fight")
    for i,damage in enumerate([(0,0), *carry]):
        start=tuple(map(int,damage))
        if i:
            compare(root,2*i,start,stocks=(1,1))
        compare(root,2*i+1,(*start,300,300))
    print("PASS Across Time and Quick Clear in the same fight on both seats",flush=True)


def exercise_run(root, wait_for, press, confirm, capture, compare):
    """Play seven actual matches, using the portal after every non-final win."""
    def log():
        return session_log(root/"0")

    def wait(pattern, n=1):
        return wait_for(lambda: len(re.findall(pattern, log()))>=n, pattern, 150)

    scene, fight, visits, defeats = 1, 1, 0, 0
    damage = (0,0)
    while fight<=7:
        print(f"Practice scene {scene} / fight {fight} / opening {damage}",flush=True)
        wait(rf"score: game {scene} ")
        wait_for(lambda: all((root/s/f"Encounter-{scene:03}.slp").exists() for s in ("0","1")), "paired replay")
        time.sleep(.45)
        audit_battle(root,scene,fight,damage,compare)
        wait(fr"play: screen [45] ballot|sanctuary: visit ",fight+defeats)
        last = re.findall(r"play: screen [45] ballot|sanctuary: visit ",log())[-1]
        if last.startswith("play: screen 5"):
            defeats+=1
            capture(f"loss-{fight}")
            if defeats>1:
                break
            confirm()
            wait(rf"play: continue fight {fight} after game {scene-visits}")
            scene+=1
            damage=(0,0)
            continue
        if fight==7:
            if not last.startswith("play: screen 4"):
                raise ValueError("Missing finale result")
            break
        visits+=1
        wait("sanctuary: movement ready",visits)
        time.sleep(.6)
        capture(f"rest-{fight}")
        hearts = int(re.findall(rf"sanctuary: visit {visits} before fight \d+ hearts (\d+)",log())[-1])
        heal=hearts>0
        if heal:
            agreements=log().count("sanctuary: votes 1 1 ")
            press("f")
            press("j")
            wait("sanctuary: votes 1 1 ",agreements+1)
        press("d",hold=2.1)
        wait(rf"sanctuary: portal visit {visits}, next fight {fight+1}")
        wait(r"coop: next A ",visits)
        carry = list(map(int,re.findall(r"coop: next A (\d+) B (\d+) hearts (\d+)",log())[-1]))
        if carry[2]!=hearts-int(heal) or (heal and carry[0]!=0):
            raise ValueError("Wrong balance leaving Rest")
        room = (root/"0"/f"Encounter-{scene+1:03}.slp").read_bytes()
        states=frames(room)
        initial=tuple(states[min(states)[0],i].damage for i in (0,1))
        if setup(room)[0]!=85 or carry[1]!=initial[1] or (not heal and carry[0]!=initial[0]):
            raise ValueError("Wrong damage leaving Rest")
        compare(root,scene+1,initial,stocks=(1,1))
        damage=tuple(carry[:2])
        scene+=2
        fight+=1
    press("q",hold=.5,during=lambda: capture("recap"))
    if fight!=7 or visits!=6:
        raise ValueError(f"Stopped before the last fight at {fight}")
    for seat in ("0","1"):
        report=session_log(root/seat)
        if (report.count("desyncs 0 result completed")!=scene or
                report.count("score: game ")!=scene-visits or
                report.count("sanctuary: portal visit ")!=6):
            raise ValueError("Unexpected completed scene count")
    audit_progress(root,scene)
    print(f"Verified {scene} scenes, {visits} visits, {defeats} team losses",flush=True)
    return scene


def audit_progress(root, count):
    """Reconstruct the whole Run from each seat, including KOs and visits."""
    logs = [session_log(root / s) for s in ("0", "1")]
    pattern = r"^(?:classic: seed|themed:|coop: game|coop: next|challenge:|goal:|score:|sanctuary: (?:visit|portal)|play: continue)[^\r\n]*"
    if re.findall(pattern,logs[0],re.M)!=re.findall(pattern,logs[1],re.M):
        raise ValueError("Seats disagree on the confirmed Classic history")
    log=logs[0]
    carries=re.findall(r"coop: next A (\d+) B (\d+) hearts (\d+)",log)
    fight, visits, hearts, losses = 1, 0, 2, 0
    pending=None
    for scene in range(1,count+1):
        data=(root/"0"/f"Encounter-{scene:03}.slp").read_bytes()
        if setup(data)[0]==85:
            if pending is None or fight==7:
                raise ValueError("Unscheduled Rest")
            room=frames(data)
            if tuple(room[min(room)[0],i].damage for i in (0,1))!=pending:
                raise ValueError("Wrong starting damage in Rest")
            spent=int(hearts>0)
            hearts-=spent
            if tuple(map(int,carries[visits]))!=(0 if spent else pending[0],pending[1],hearts):
                raise ValueError("Wrong portal receipt")
            pending=None
            visits+=1
            fight+=1
            continue
        if pending is not None or not re.search(
                rf"classic: seed 33811 game {scene} fight {fight}/7 .* hearts {hearts}$",log,re.M):
            raise ValueError(f"Missing Rest or incorrect Heart balance at fight {fight}")
        team=re.findall(rf"coop: game {scene} port [01] stocks (\d+) sync \d+ percent (\d+)",log)
        if len(team)!=2:
            raise ValueError("Missing partner result")
        if all(stock=="0" for stock,_ in team):
            losses+=1
            continue
        pending=tuple(int(damage) if stock!="0" else 100 for stock,damage in team)
        hearts+=int(bool(re.search(rf"challenge: game {scene} .* earned hearts ",log)))
    if fight!=7 or visits!=6 or losses>2 or count!=13+min(losses,1):
        raise ValueError("Did not finish a seven-fight Hard Run")
    if not re.search(r"play: screen 4 ballot" if pending else r"play: screen 5 ballot",log):
        raise ValueError("Missing result screen")


if __name__ == "__main__":
    # Recheck a saved rehearsal without opening a display or starting a match.
    import sys
    from pathlib import Path
    from arena_window import verify_pair, verify_scores

    directory = Path(sys.argv[1])
    history = session_log(directory / "0")
    total = history.count("desyncs 0 result completed")
    audit_progress(directory, total)
    if session_log(directory/"1").count("desyncs 0 result completed")!=total:
        raise ValueError("Different scene counts")
    exits = re.findall(r"coop: next A (\d+) B (\d+)", history)
    opening = (0, 0)
    rooms = 0
    for index in range(1, total+1):
        replay = (directory/"0"/f"Encounter-{index:03}.slp").read_bytes()
        if setup(replay)[0]==85:
            samples = frames(replay)
            start = tuple(samples[min(samples)[0], p].damage for p in (0,1))
            verify_pair(directory,index,start,stocks=(1,1))
            opening = tuple(map(int, exits[rooms]))
            rooms += 1
        else:
            audit_battle(directory,index,rooms+1,opening,verify_pair)
            if index<total and setup((directory/"0"/f"Encounter-{index+1:03}.slp").read_bytes())[0]!=85:
                if f"play: continue fight {rooms+1} after game {index-rooms}" not in history:
                    raise ValueError("Missing continue after the lost attempt")
            opening = (0, 0)
    verify_scores(directory,total,classic=True,visits=True)
    print(f"PASS two recordings, {total-rooms} attempts and {rooms} portal visits")
