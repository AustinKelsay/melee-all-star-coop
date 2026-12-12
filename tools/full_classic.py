"""Drive and audit an isolated assisted Classic. Never registers a career."""
import os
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


def milestone_in_play(log):
    # Skip Ready/Go and capture an actual exchange on the new stage.
    fight=log.partition("themed: game 5 ")[2]
    return any(int(n)>=210 for n in re.findall(r"online frame (\d+) wall",fight))


def native_milestone(root, wait_for, press, capture, host, guest):
    """Play the normal hosted Practice opener, then two unassisted CPU teams."""
    def both(predicate, label):
        def ready():
            for seat in ("0","1"):
                log=session_log(root/seat)
                if "coop: interrupted" in log:
                    raise ValueError("Peer interrupted before "+label)
                if not predicate(log):
                    return False
            return True
        wait_for(ready,label,360)

    def reached(log, visit):
        if "play: screen 5 ballot" in log:
            raise ValueError(f"Team lost before portal {visit}")
        return log.count("sanctuary: movement ready")>=visit

    for visit in (1,2):
        both(lambda log: reached(log,visit),f"portal {visit}")
        time.sleep(1)
        capture(f"portal-{visit}",guest)
        if visit==1 and os.getenv("COOP_TEST_SCOUT")=="1":
            def inspect():
                press("f",title=guest)
                capture("guest-duo",guest)
                capture("host-room",host)
            press("q",title=guest,hold=.5,during=inspect)
            if any("sanctuary: votes " in session_log(root/s) for s in ("0","1")):
                raise ValueError("Scouting caused a healing vote")
        if visit==2:
            press("f",title=host)
            both(lambda log: "sanctuary: votes 1 0 " in log,"host's proposal")
            press("f",title=guest)
            both(lambda log: "sanctuary: votes 1 1 " in log,"guest's agreement")
            capture("opening",host)
        press("d",title=host,hold=3)
        both(lambda log: f"sanctuary: portal visit {visit}, next fight {visit+1}" in log,"confirmed exit")
        print(f"Both cleared portal {visit}",flush=True)
    both(lambda log: "themed: game 5 Balloon Club level 3" in log,"themed pairing")
    capture("milestone-load",host)
    both(lambda log: log.count("play: screen 2 ballot")>=5,"milestone start")
    if os.getenv("COOP_CAPTURE"):
        # The Windows logger writes campaign and engine output separately.
        wait_for(lambda: milestone_in_play(session_log(root/"0")), "live milestone", 150)
    capture("milestone-host",host)
    capture("milestone-guest",guest)
    both(lambda log: "score: game 5 " in log,"third result")
    capture("milestone-result",guest)


def verify_native_milestone(root,compare):
    """Compare the confirmed offer, replays and both portal receipts."""
    history = confirmed_history(root)
    damage = (0,0)
    receipts = []
    for scene, expected in ((1,(28,2,20,1,1)),(3,(8,6,1,1,1)),(5,(31,4,15,3,3))):
        data=(root/"0"/f"Encounter-{scene:03}.slp").read_bytes()
        if setup(data)!=expected:
            raise ValueError(f"Wrong stage, pair or levels in scene {scene}")
        cpu = 300 if scene==1 else 0
        compare(root,scene,(*damage,cpu,cpu))
        if scene==5:
            break
        # Portal timing can change the match. Read final damage directly
        # from combat, independently of the room and the campaign log.
        battle=frames(data)
        end=max(battle)[0]
        damage=tuple(int(p.damage) if p.stocks else 100 for p in (battle[end,0],battle[end,1]))
        compare(root,scene+1,damage,stocks=(1,1))
        if scene==3:
            if not damage[0]:
                raise ValueError("No damage to heal")
            damage=(0,damage[1])
        receipts.append((*damage,3 if scene==1 else 2))
    for seat in ("0","1"):
        folder=root/seat
        log=session_log(folder)
        if ("lineup: Themed goals Classic finale Elite" not in log or
                "themed: game 5 Balloon Club level 3" not in log or "record: v" in log):
            raise ValueError(f"Wrong Practice lineup on seat {seat}")
        for scene in range(1,6):
            name=f"Encounter-{scene:03}.slp"
            actual=setup((folder/name).read_bytes())
            if actual!=setup((root/"0"/name).read_bytes()) or (scene%2==0 and actual[0]!=85):
                raise ValueError(f"Unexpected replay setup on seat {seat}, scene {scene}")
    carries=re.findall(r"coop: next A (\d+) B (\d+) hearts (\d+)",history)
    if [tuple(map(int,row)) for row in carries]!=receipts:
        raise ValueError("Missing save or P1 heal")
    print("PASS native Balloon Club, both portals, matching levels and carryover",flush=True)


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
    if os.getenv("COOP_CAPTURE"):
        wait_for(lambda: milestone_in_play(log()), "milestone HUD", 150)
        capture("fight-wide")
        resize(864)
        capture("fight-narrow")
        resize(1152)
    wait_for(lambda: "challenge: game 5 Quick Clear " in log(), "third challenge", 150)
    capture("clear")
    wait_for(lambda: log().count("sanctuary: movement ready")>=3, "Rest after milestone", 150)
    press("o",hold=.65,during=lambda: capture("defeated"))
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
        if fight==3 and os.getenv("COOP_TEST_SCOUT")=="1":
            def browse():
                capture("roster-3")
                press("j")
                capture("upcoming-duo")
                press("j")
                capture("previous-duo")
            before=log().count("sanctuary: votes ")
            press("o",hold=.5,during=browse)
            if log().count("sanctuary: votes ")!=before:
                raise ValueError("P2 guide changed a vote")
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


def confirmed_history(root):
    """Check all campaign decisions, even across split Windows logs."""
    logs = [session_log(root / s) for s in ("0", "1")]
    pattern = r"^(?:classic: seed|themed:|coop: game|coop: next|challenge:|goal:|score:|sanctuary: (?:visit|portal)|play: continue)[^\r\n]*"
    if re.findall(pattern,logs[0],re.M)!=re.findall(pattern,logs[1],re.M):
        raise ValueError("Seats disagree on the confirmed Classic history")
    return logs[0]


def audit_progress(root, count):
    """Reconstruct the whole Run from each seat, including KOs and visits."""
    log=confirmed_history(root)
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
