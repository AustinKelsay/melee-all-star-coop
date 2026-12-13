"""Paired native Practice rehearsals. Only the ordinary opener gets assisted damage."""
import os
import re
import time

from arena_replay import frames, session_log
from classic_opener import setup
from full_classic import EASY_SHORT_ROUTE as ROUTE
from full_classic import check_team_slots, confirmed_history, final_players, verify_finales, verify_results, verify_survivors

GOALS = {1:"Stand Together",5:"Guard P2"}


def transition(fight, opening, final, hearts):
    if final==(None,None):
        return False,False,hearts,(0,0)
    bonus = ((fight==1 and None not in final) or
             (fight==5 and final[1] is not None and final[1]-opening[1]<=25))
    hearts+=bonus
    a,b=(100 if p is None else p for p in final)
    # Save after the first fight, then spend on P1 when hurt.
    heal=1<fight<len(ROUTE) and a>0 and hearts>0
    return True,bonus,hearts-heal,(0 if heal else a,b)


def retry_allowed(fight,losses,final_attempts,rematch):
    if fight==len(ROUTE):
        return rematch and final_attempts==1
    return losses<3


def check_final_retry(retries,first_attempt):
    if [n for fight,n in retries if fight==len(ROUTE)]!=[first_attempt]:
        raise ValueError("Expected one shared continue after the first Boss Duo loss")


def check_waiting(logs,previous):
    if any("play: retry after game " in log or log.count("play: continue fight ")!=previous
           for log in logs):
        raise ValueError("A single vote or a recap input started the retry")


def review_retry(root,press,capture,host,guest,previous,label,release_over=None):
    # Host is ready. A guest confirm while reading the recap must
    # be consumed before it can reach the shared continue ballot.
    if release_over:
        release_over("q","f","retry-host-release",title=host)
    press("f",title=host)
    def inspect_recap():
        press("f",title=guest)
        capture(label,guest)
    press("q",title=guest,hold=.6,during=inspect_recap)
    if release_over:
        release_over("q","f","retry-guest-release",title=guest)
    time.sleep(.6)
    capture("waiting-for-guest",guest)
    check_waiting([session_log(root/s) for s in ("0","1")],previous)
    press("f",title=guest)


def inspect_team(root,press,capture,host,guest,fight):
    owner,other=(guest,host) if fight==2 else (host,guest)
    def votes():
        return [session_log(root/s).count("sanctuary: votes ") for s in ("0","1")]
    before=votes()
    def inspect():
        press("h",title=owner)
        capture(f"stats-{fight}",owner)
        capture(f"field-{fight}",other)
        press("f","g","d",title=owner)
        press("h",title=owner)
        capture(f"roster-{fight}",owner)
    press("q",title=owner,during=inspect,hold=.55)
    time.sleep(.6)
    if votes()!=before:
        raise ValueError("A team stats input changed a vote")


def exercise(root,wait_for,press,confirm,capture,host,guest,rematch=False,release_over=None):
    def both(test,label):
        def ready():
            logs=[session_log(root/s) for s in ("0","1")]
            if any("coop: interrupted" in log for log in logs):
                raise ValueError("Lost peer before "+label)
            return all(test(log) for log in logs)
        wait_for(ready,label,360)

    scene=fight=1
    losses=final_attempts=0
    rooms=[]
    while True:
        if fight==len(ROUTE):
            final_attempts+=1
        print(f"Native fight {fight} / scene {scene}",flush=True)
        both(lambda log: f"game {scene} fight {fight}/7 " in log,"next match")
        if os.getenv("COOP_CAPTURE"):
            both(lambda log: log.count("play: screen 2 ballot")>=scene,"battle start")
            time.sleep(5)
            capture(f"guest-{scene}",guest)
            if fight==len(ROUTE):
                capture(f"boss-host-{final_attempts}",host)
                time.sleep(3)
                capture(f"boss-guest-{final_attempts}",guest)
        both(lambda log: f"score: game {scene} " in log,"confirmed fight")
        both(lambda log: log.count("play: screen 5 ballot")+log.count("play: screen 4 ballot")+
             log.count("sanctuary: visit ")>=fight+losses,"outcome")
        log=session_log(root/"0")
        lost=log.count("play: screen 5 ballot")>losses
        if (not lost and fight==len(ROUTE)) or (lost and not retry_allowed(fight,losses,final_attempts,rematch)):
            time.sleep(.7)
            capture("result",guest)
            press("q",title=guest,hold=.6,during=lambda: capture("recap",guest))
            if release_over:
                release_over("q","f","result-host-release",title=host)
                release_over("q","f","result-guest-release",title=guest)
                check_waiting([session_log(root/s) for s in ("0","1")],losses)
                capture("result-restored",guest)
            return scene,rooms
        if lost:
            losses+=1
            time.sleep(.8)
            capture(f"retry-{scene}",host)
            if fight==len(ROUTE):
                review_retry(root,press,capture,host,guest,losses-1,"before-retry",release_over)
            else:
                confirm()
            both(lambda log: log.count("play: continue fight ")>=losses,"shared continue")
            scene+=1
            continue
        both(lambda log: log.count("sanctuary: movement ready")>=fight,"open portal")
        time.sleep(1)
        capture(f"room-{fight}",guest)
        final=final_players(frames((root/"0"/f"Encounter-{scene:03}.slp").read_bytes()))
        hearts=int(re.findall(r"sanctuary: visit \d+ before fight \d+ hearts (\d+)",log)[-1])
        if fight>1 and hearts and final[0]!=0:
            for title, vote in ((host,"1 0"),(guest,"1 1")):
                press("f",title=title)
                both(lambda log: f"sanctuary: votes {vote} " in log.rsplit("sanctuary: visit ",1)[-1],"vote "+vote)
        if rematch and fight in (2,5):
            inspect_team(root,press,capture,host,guest,fight)
        press("d",title=host,hold=3)
        both(lambda log: f"sanctuary: portal visit {fight}, next fight {fight+1}" in log,"portal")
        rooms.append(scene+1)
        scene+=2
        fight+=1


def verify(root,count,rooms,compare,rematch=False):
    log=confirmed_history(root)
    for seat in ("0","1"):
        history=session_log(root/seat)
        if ("lineup: Themed goals Classic finale Boss Duo" not in history or
                "record: v" in history or (root/seat/"career").exists()):
            raise ValueError("Wrong guest rules or career credit in Practice")
    opening=(0,0)
    fight,hearts,earned=1,2,0
    carries=[]
    goals=[]
    visits=[]
    retries=[]
    pending=None
    for scene in range(1,count+1):
        name=f"Encounter-{scene:03}.slp"
        data=(root/"0"/name).read_bytes()
        guest=(root/"1"/name).read_bytes()
        check_team_slots(data,solo=False)
        check_team_slots(guest,solo=False)
        actual=setup(data)
        if actual!=setup(guest):
            raise ValueError("Replays disagree on setup")
        if pending is not None:
            if actual[0]!=85:
                raise ValueError("Missing room")
            compare(root,scene,pending,stocks=(1,1))
            visits.append(scene)
            carries.append((*opening,hearts))
            pending=None
            continue
        stage,a,b,level=ROUTE[fight-1]
        if (actual[0]!=stage or {a,b}!=set(actual[1:3]) or actual[3:]!=(level,level) or
            f"classic: seed 33811 game {scene} fight {fight}/7 stage {stage} pair {a} {b} level {level} hearts {hearts}" not in log):
            raise ValueError(f"Wrong lineup or Heart count in scene {scene}")
        cpu=300 if scene==1 else 0
        stock=2 if fight==len(ROUTE) else 1
        compare(root,scene,(*opening,cpu,cpu),stocks=(1,1,stock,stock))
        final=verify_survivors(log,scene,frames(data))
        won,bonus,balance,opening=transition(fight,opening,final,hearts)
        earned+=bonus
        if fight in GOALS:
            state="open" if not won else "earned" if bonus else "missed"
            goals.append(f"challenge: game {scene} {GOALS[fight]} {state} hearts {hearts+bonus} total {earned}")
        hearts=balance
        if scene==count:
            break
        if not won:
            retries.append((fight,scene-len(visits)))
        else:
            pending=tuple(100 if p is None else p for p in final)
            fight+=1
    def numbers(pattern):
        return [tuple(map(int,row)) for row in re.findall(pattern,log)]
    if (visits!=list(rooms) or numbers(r"coop: next A (\d+) B (\d+) hearts (\d+)")!=carries or
        numbers(r"play: continue fight (\d+) after game (\d+)")!=retries or
        re.findall(r"^challenge: game .*",log,re.M)!=goals):
        raise ValueError("Wrong carries, continue or goal receipt")
    if fight!=len(ROUTE) or len(visits)!=6 or count in rooms:
        raise ValueError(f"Script stopped at fight {fight} after {len(retries)} retries")
    for seat in ("0","1"):
        verify_results(session_log(root/seat),len(retries)+int(not won),won)
    if rematch:
        check_final_retry(retries,count-len(visits)-1)
        verify_finales(root,len(ROUTE),ROUTE[-1][1:3],(2,2))
    print(f"Boss Duo {'win' if won else 'loss'}, {earned}/2 goals, {len(retries)} retries, six portals")


def recording_names(host,guest,*,milestone):
    count=len(host)
    if milestone and count!=5:
        raise ValueError("Expected five milestone scenes")
    if not milestone and count<13:
        raise ValueError("Expected both sets through fight seven")
    expected=[f"Encounter-{i:03}.slp" for i in range(1,count+1)]
    if host!=expected or guest!=expected:
        raise ValueError("Need the same consecutive recordings from both players starting at 001")
    return expected


if __name__=="__main__":
    import argparse
    from pathlib import Path
    from arena_replay import verify_confirmations
    from arena_window import verify_pair, verify_scores
    from native.report import summaries

    parser=argparse.ArgumentParser(description="Recheck a private paired rehearsal")
    parser.add_argument("folder",type=Path)
    mode=parser.add_mutually_exclusive_group()
    mode.add_argument("--rematch",action="store_true",help="Require a verified Boss Duo retry")
    mode.add_argument("--milestone",action="store_true",help="Check the guest crossing and first themed duo")
    args=parser.parse_args()
    root=args.folder
    files=[sorted(p.name for p in (root/s).glob("Encounter-*.slp")) for s in ("0","1")]
    try:
        names=recording_names(*files,milestone=args.milestone)
    except ValueError as error:
        parser.error(str(error))
    rooms=[i for i,name in enumerate(names,1) if setup((root/"0"/name).read_bytes())[0]==85]
    if args.milestone and rooms!=[2,4]:
        parser.error("Expected a Sanctuary visit after each of the first two fights")
    verify_confirmations(root,len(names),rooms)
    verify_scores(root,len(names),classic=True,visits=True)
    if args.milestone:
        from full_classic import verify_native_milestone
        verify_native_milestone(root,verify_pair)
    else:
        verify(root,len(names),rooms,verify_pair,args.rematch)
    codes=[[row.split()[2] for row in summaries(root/s)] for s in ("0","1")]
    if codes[0]!=codes[1] or len(codes[0])!=len(names)-len(rooms):
        raise ValueError("Missing or mismatched launcher receipts")
    print(f"PASS {len(names)} scenes, {len(codes[0])} matching fight codes")
