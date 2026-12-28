"""Drive Classic rehearsals and audit isolated campaign recordings."""
import os
import re
import time
from dataclasses import dataclass, replace
from arena_replay import frames, session_log
from classic_opener import game_start, setup


@dataclass(frozen=True)
class Fixture:
    difficulty: str
    finale: str
    hearts: int
    continues: int | None
    route: tuple
    goals: str = 'Teamwork'
    ai: str = 'progressive'
    solo: bool = False
    seed: int = 33811
    assisted: bool = True
    captains: tuple = ()
    paired: bool = False
    pro_partner: bool = False
    lineup: str = "Themed"
    items: str = "curated"

    def opening(self,team,fight=1):
        # Practice assists fight one on every attempt, even after a continue.
        rival=300 if self.assisted and (not self.paired or fight==1) else 0
        return (*team,rival,rival)

    @property
    def length(self):
        return len(self.route)

    def stocks(self, fight, left, right):
        if fight in self.captains:
            leader=self.route[fight-1][1]
            return (1,1,1+int(left==leader),1+int(right==leader))
        if fight!=self.length:
            return (1,1,1,1)
        first=self.route[-1][1]
        def lives(fighter):
            return 2 if self.finale=="Boss Duo" or (self.finale=="Encore" and fighter==first) else 1
        return (1,1,lives(left),lives(right))


# Frozen seed 33811 expectations, independent of the game being audited.
SHORT = Fixture("hard", "Encore", 2, 1, (
    (28,2,20,5),(8,6,1,5),(31,4,15,7),(3,14,13,7),
    (31,16,21,7),(3,18,19,9),(32,12,9,9)))
EASY_SHORT_ROUTE = ((28,2,20,1),(8,6,1,1),(31,4,15,3),(3,14,13,3),
         (31,16,21,4),(3,18,19,6),(32,12,9,6))
STANDARD = Fixture("normal", "Elite", 3, 2, (
    (28,2,20,3),(8,6,22,3),(31,4,15,5),(3,14,13,4),
    (31,3,21,5),(3,18,19,6),(8,8,23,6),(3,7,11,6),
    (8,16,10,8),(31,25,0,7),(3,24,17,8),(28,1,5,9),(32,12,9,9)))
EXTENDED = Fixture("easy", "Elite", 5, None, (
    (28,2,20,1),(8,6,1,1),(31,4,15,2),(3,12,13,1),(31,3,22,1),
    (3,18,19,3),(8,8,25,2),(3,7,11,2),(8,16,10,3),(31,5,0,2),
    (3,24,17,3),(28,9,23,4),(31,14,21,3),(8,11,10,3),(28,1,5,4),
    (31,0,20,4),(3,3,15,4),(28,8,7,5),(31,23,25,4),(3,19,2,4),
    (8,13,24,6),(3,18,4,5),(8,22,16,5),(31,6,21,6),(32,12,9,6)))
RUNS = {"full": SHORT, "boss": replace(SHORT,finale="Boss Duo"), "standard": STANDARD, "extended": EXTENDED,
        "boss-easy": Fixture("easy","Boss Duo",2,None,EASY_SHORT_ROUTE,ai="vanilla"),
        "doubles": replace(STANDARD,goals="Doubles")}
RUNS["boss-solo"]=replace(RUNS["boss-easy"],solo=True)
RUNS["pro-solo"]=Fixture("easy","Elite",2,None,(
    (28,2,20,1),(8,6,1,1),(31,14,7,2),(3,4,13,3),
    (31,16,21,4),(3,17,10,5),(32,9,12,6)),
    goals="Classic",ai="adaptive",solo=True,assisted=False,pro_partner=True,
    lineup="Shuffle",items="off")
CLEAR_RETRIES = 5
PAIRED_RETRIES = 16  # Per fight in the long trained and branching checks.
DUOS = {3:"Balloon Club", 6:"Secret Identity", 9:"Charge Shots", 12:"Heavyweights"}


@dataclass(frozen=True)
class CaptainPractice:
    launch: str
    seed: int
    level: int
    rivals: tuple
    native: bool = False
    goal: str | None = None

    def stocks(self,left,right):
        if {left,right}!=set(self.rivals):
            raise ValueError("Wrong Captain matchup")
        return (2,1) if left==self.rivals[0] else (1,2)


def captain_practice(route):
    # Both are fight three on Battlefield, with different leaders and goals.
    if route=="first":
        return CaptainPractice("solo ROUTE=first LINEUP=captains FIGHT=3",33811,2,(4,15))
    if route:
        raise ValueError("Use ROUTE=first or omit ROUTE for the Hard Captain check")
    return CaptainPractice("solo SELECT=native LENGTH=7 DIFFICULTY=hard SEED=1 "
                           "LINEUP=captains GOALS=doubles FIGHT=3",1,6,(6,21),True,"Full Credit")


def fixture_for(history):
    level=re.search(r"game 1 fight 1/\d+ [^\n]*?level (\d+)\b",history)
    for run in RUNS.values():
        if run.solo!=("solo: P1 GC port " in history):
            continue
        if (level and int(level[1])==run.route[0][3] and f"game 1 fight 1/{run.length} " in history and
                f"lineup: {run.lineup} goals {run.goals} finale {run.finale}" in history.splitlines()
                and run.pro_partner==("Pro partner 20" in history)):
            return run
    raise ValueError("Unknown full Classic rehearsal")


def milestone(fight):
    """Classic milestones count fights, excluding retries and Sanctuary visits."""
    return fight > 0 and fight % 3 == 0


def verify_roster(attempts,length,*,themed=True):
    """Count opponents from the replay slots, folding only genuine retries."""
    seen = {}
    for number,a,b,name in attempts:
        pair = tuple(sorted((a,b)))
        if number in seen:
            if seen[number]!=(pair,name) or number!=len(seen):
                raise ValueError("Continue changed the named fight or opponents")
            continue
        if number!=len(seen)+1 or bool(name)!=(themed and milestone(number)):
            raise ValueError("Missing fight or unexpected milestone")
        seen[number]=(pair,name)
    roster={fighter for pair,_ in seen.values() for fighter in pair}
    duos={name for _,name in seen.values() if name}
    for first in range(1,length+1,13):
        dealt=[p for n,(pair,_) in seen.items() if first<=n<first+13 for p in pair]
        if len(dealt)!=len(set(dealt)):
            raise ValueError("Repeated opponent before the deck reset")
    if (len(seen)!=length or len(roster)!=min(26,length*2) or not roster<=set(range(26))
            or len(duos)!=(length//3 if themed else 0)):
        raise ValueError("Incomplete roster or repeated opponents or duos")
    return len(roster)


def final_players(battle):
    """A KO ends that port's post-frame stream before the match ends."""
    last=max(battle)[0]
    damage=[]
    for port in (0,1):
        end=max(f for f,p in battle if p==port)
        player=battle[end,port]
        if player.stocks and end!=last:
            raise ValueError(f"Truncated final frames for P{port+1}")
        damage.append(int(player.damage) if player.stocks else None)
    return tuple(damage)


def verify_ai(log,scene,fight,length,ai="progressive"):
    # The engine reports one CPU setting per scene, including Rest visits.
    modes=re.findall(r"20XX CPUs (on|off)\b",log)
    enabled=ai in ("competitive","pro","adaptive","pro+","adaptive+") or (ai=="progressive" and fight>length//2)
    expected="on" if enabled else "off"
    if len(modes)<scene or modes[scene-1]!=expected:
        raise ValueError(f"Wrong {ai} CPU style in scene {scene}")


def verify_team(players,solo,rest=False,*,pro_partner=False):
    # P2 becomes a neutral controller in Solo Rest. A CPU must never choose a Heart.
    cpu=solo and not pro_partner
    expected=((2,0,0,1),(20,int(cpu and not rest),0,7 if cpu or (solo and rest) else 1))
    if players!=expected:
        raise ValueError(f"Wrong teammate or controller in rehearsal: {players}")


def check_team_slots(data,*,solo,pro_partner=False):
    # Fighter, controller type, team and CPU level in the Slippi game start.
    pos=game_start(data)+0x65
    players=tuple(tuple(data[pos+port*0x24+k] for k in (0,1,9,15)) for port in (0,1))
    verify_team(players,solo,rest=setup(data)[0]==85,pro_partner=pro_partner)


def audit_battle(root, scene, fight, damage, compare, fixture):
    for seat in ("0", "1"):
        folder = root/seat
        data = (folder/f"Encounter-{scene:03}.slp").read_bytes()
        log = session_log(folder)
        plan = re.search(rf"classic: seed {fixture.seed} game {scene} fight {fight}/{fixture.length} stage (\d+) pair (\d+) (\d+) level (\d+)", log)
        if not plan:
            raise ValueError(f"Missing fight {fight} plan on seat {seat}")
        stage, a, b, level = map(int, plan.groups())
        actual, left, right, lv1, lv2 = setup(data)
        if actual!=stage or sorted((a,b))!=sorted((left,right)) or (lv1,lv2)!=(level,level):
            raise ValueError(f"Wrong stage or opponents for fight {fight}")
        if ((stage,a,b,level)!=fixture.route[fight-1] or
                f"lineup: {fixture.lineup} goals {fixture.goals} finale {fixture.finale}" not in log):
            raise ValueError("The seeded lineup, settings or difficulty changed")
        info=game_start(data)+5
        items=(data[info+11],data[info+0x20:info+0x28].hex())
        if items!=((1,"fffffff88012608f") if fixture.items=="curated" else (255,"fffffff80000000f")):
            raise ValueError(f"Lost {fixture.items} item rule")
        verify_ai(log,scene,fight,fixture.length,fixture.ai)
        if not fixture.assisted or fixture.paired:
            check_team_slots(data,solo=fixture.solo,pro_partner=fixture.pro_partner)
        if "record: v" in log or (folder.parent/"career").exists():
            raise ValueError("The isolated Run received career credit")
    horizontal=compare(root, scene, fixture.opening(damage,fight), stocks=fixture.stocks(fight,left,right))
    if fixture.pro_partner:
        from journey_window import player_frames
        from pro_replay import check_trained_fight
        player_frames(data,horizontal,fixture.solo)
        check_trained_fight(root,scene,fight)
    return horizontal


def milestone_in_play(log):
    # Skip Ready/Go and capture an actual exchange on the new stage.
    fight=log.partition("themed: game 5 ")[2]
    return any(int(n)>=210 for n in re.findall(r"online frame (\d+) wall",fight))


def verify_guest_crossing(room):
    """The guest jumped and waited past P1's eventual exit while P1 stayed left."""
    last=max(f for f,p in room if p==0)
    exit_x=room[last,0].x
    if exit_x<=0:
        raise ValueError("Leader never crossed the room")
    jumped=False
    waiting=0
    for frame in range(1,last):
        host,guest=room.get((frame,0)),room.get((frame,1))
        if guest and guest.y>8 and guest.x<0:
            jumped=True
        if jumped and host and host.x<-40 and guest and guest.x>exit_x:
            waiting+=1
            if waiting>=30:
                return
        else:
            waiting=0
    raise ValueError("Missing guest jump and independent wait beyond the portal")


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
        if visit==1:
            press("h",title=guest,hold=.18)
            time.sleep(1)
            press("d",title=guest,hold=1.7)
            time.sleep(1)
            capture("guest-past-portal",guest)
            capture("leader-at-tree",host)
            for seat in ("0","1"):
                history=session_log(root/seat)
                if "sanctuary: portal visit " in history or "sanctuary: votes " in history:
                    raise ValueError("The guest moved the team or changed a vote while exploring")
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


def verify_milestone_choices(history):
    decisions=re.findall(r"^sanctuary: (visit .*|portal .*|votes .*|split .*)$",history,re.M)
    normalized=[re.sub(r" frame \d+$","",row) for row in decisions]
    if normalized!=["visit 1 before fight 2 hearts 3","portal visit 1, next fight 2",
                    "visit 2 before fight 3 hearts 3","votes 1 0","votes 1 1",
                    "portal visit 2, next fight 3"]:
        raise ValueError("Missing or unexpected portal, vote or Heart balance")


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
        final=verify_survivors(history,scene,frames(data))
        if scene==1 and (None in final or re.findall(r"^challenge: .*",history,re.M)!=[
                "challenge: game 1 Stand Together earned hearts 3 total 1"]):
            raise ValueError("Stand Together payout does not match the opener")
        if scene==5:
            break
        # Portal timing can change the match. Read final damage directly
        # from combat, independently of the room and the campaign log.
        damage=tuple(100 if d is None else d for d in final)
        compare(root,scene+1,damage,stocks=(1,1))
        if scene==3:
            if not damage[0]:
                raise ValueError("No damage to heal")
            damage=(0,damage[1])
        receipts.append((*damage,3 if scene==1 else 2))
    for seat in ("0","1"):
        folder=root/seat
        log=session_log(folder)
        verify_milestone_choices(log)
        if ("lineup: Themed goals Classic finale Elite" not in log or
                "themed: game 5 Balloon Club level 3" not in log or "record: v" in log):
            raise ValueError(f"Wrong Practice lineup on seat {seat}")
        for scene in range(1,6):
            name=f"Encounter-{scene:03}.slp"
            recording=(folder/name).read_bytes()
            check_team_slots(recording,solo=False)
            if scene==2:
                verify_guest_crossing(frames(recording))
            actual=setup(recording)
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
    if os.getenv("COOP_CAPTURE"):
        time.sleep(.8)
        capture("target-rush")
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


def doubles_result(goal, battle, attackers):
    """Independently reconstruct damage and credit from the two one-stock CPUs."""
    hits=set()
    kos=[0,0]
    outs=[]
    for p in (2,3):
        previous=None
        for frame, port in sorted(k for k in battle if k[1]==p):
            sample=battle[frame,port]
            if previous is not None:
                who=attackers[frame,port]
                if frame>=0 and sample.damage>previous.damage and who in (0,1):
                    hits.add(who)
                if sample.stocks<previous.stocks:
                    outs.append(frame)
                    if who in (0,1):
                        kos[who]+=1
                    break
            previous=sample
    if len(outs)!=2:
        raise ValueError("Expected both CPU eliminations for this win")
    gap=abs(outs[1]-outs[0])
    if goal=="One-Two":
        return gap<=600, f"{(gap+59)//60}s / 10s"
    if goal=="Split KOs":
        return kos==[1,1], f"P1 {kos[0]}  /  P2 {kos[1]}"
    if goal=="Tag Team":
        return len(hits)==2, {0:"0 / 2 hit",1:"P2 no hit" if 0 in hits else "P1 no hit",2:"Both hit"}[len(hits)]
    if goal=="Full Credit":
        return sum(kos)==2, f"{sum(kos)} / 2 KOs"
    raise ValueError("Unexpected Doubles goal")


def verify_first_goal(log,goal,battle,attackers):
    """Rebuild a Standard opener's receipt from its two enemy stocks."""
    earned,detail=doubles_result(goal,battle,attackers)
    hearts=3+int(earned)
    verdict="earned" if earned else "missed"
    expected=[f"goal: game 1 frames {max(battle)[0]+133} progress {int(earned)}/1 {detail}",
              f"challenge: game 1 {goal} {verdict} hearts {hearts} total {int(earned)}"]
    if [line for line in log.splitlines() if line.startswith(("goal: game 1 ","challenge: game 1 "))]!=expected:
        raise ValueError("First Doubles payout or measurement differs from the replay")
    return hearts


def expected_goals(fixture):
    if fixture.goals=="Classic":
        return {1:"Stand Together",5:"Guard P2"}
    if fixture.goals=="Doubles":
        return {1:"One-Two",5:"Split KOs",7:"Tag Team",10:"Full Credit"}
    length=fixture.length
    goals={1:"Fast Friends",5:"Cover Me"}
    if length>=13:
        goals.update({7:"Double Guard",10:"Stand Together"})
    if length==25:
        goals.update({14:"Double Guard",17:"Stand Together",21:"Cover Me",23:"Fast Friends"})
    return goals


def verify_portal_mix(mix, start):
    """A correct song list can still leave dead air under the portal exit."""
    # SDL disk sink, 48 kHz stereo float. Allow short natural rests.
    chunk=4800*2*4
    mix.seek(start)
    quiet=0
    while len(samples:=mix.read(chunk))==chunk:
        quiet=0 if any(samples) else quiet+1
        if quiet>=5:
            raise ValueError("Half a second of silence between portal and next fight")
    if mix.tell()-start < 5*chunk:
        raise ValueError("Incomplete portal audio recording")


def verify_room_music(history, visits):
    """Check actual disc decodes on the visible seat, including the next VS."""
    # Decoded sample counts identify the two tracks on the supported disc.
    theme = ("878192", "loops")
    fanfare = ("109312", "no loop")

    def songs(text):
        return re.findall(r"jukebox: song \d+ Hz, (\d+) frames, (.+)", text)

    for visit in range(1, visits+1):
        before, marker, after = history.partition(f"sanctuary: visit {visit} before fight ")
        loading = before.rsplit("scene: major 08 minor 00", 1)[-1]
        room, exit_marker, battle = after.partition(f"sanctuary: portal visit {visit},")
        title, reveal, playable = (loading+room).partition("scene: major 08 minor 02")
        if not (marker and reveal and exit_marker) or songs(title)!=[theme] or songs(playable):
            raise ValueError(f"Expected one uninterrupted room theme on visit {visit}, got {songs(title)} then {songs(playable)}")
        tracks = songs(battle.partition("score: game ")[0])
        if len(tracks)!=2 or tracks[0]!=fanfare or tracks[1][1]!="loops" or tracks[1]==theme:
            raise ValueError(f"Expected VS then stage music after visit {visit}, got {tracks}")
    print(f"Verified {visits} room themes and returns to VS")


def exercise_run(root, wait_for, press, confirm, capture, resize, compare, fixture):
    """Use the actual portal after every non-final win."""
    length = fixture.length

    def log():
        return session_log(root/"0")

    def wait(pattern, n=1):
        return wait_for(lambda: len(re.findall(pattern, log()))>=n, pattern, 150)

    scene, fight, visits, defeats = 1, 1, 0, 0
    damage = (0,0)
    goals = expected_goals(fixture)
    audio = os.getenv("COOP_TEST_AUDIO")=="1"
    mix_path = root/"0/mix.raw"
    portal_start = None
    while fight<=length:
        print(f"Classic scene {scene} / fight {fight} / opening {damage}",flush=True)
        if not fixture.assisted:
            from journey_window import play_battle
            start=f"classic: seed {fixture.seed} game {scene} fight "
            play_battle(start,scene,log,wait_for,press,capture,fixture.solo,from_left=True)
        elif os.getenv("COOP_CAPTURE") and (fight in goals or fight==length):
            start = f"classic: seed 33811 game {scene} fight "
            wait_for(lambda: "online frame 210 wall" in log().partition(start)[2]
                     or f"score: game {scene} " in log(), "goal in play", 150)
            if f"score: game {scene} " not in log():
                capture(f"final-{scene}" if fight==length else f"goal-{scene}")
        wait(rf"score: game {scene} ")
        if portal_start is not None:
            with mix_path.open("rb") as mix:
                verify_portal_mix(mix,portal_start)
            portal_start = None
        wait_for(lambda: all((root/s/f"Encounter-{scene:03}.slp").exists() for s in ("0","1")), "paired replay")
        time.sleep(.45)
        audit_battle(root,scene,fight,damage,compare,fixture)
        wait(fr"play: screen [45] ballot|sanctuary: visit ",fight+defeats)
        last = re.findall(r"play: screen [45] ballot|sanctuary: visit ",log())[-1]
        if last.startswith("play: screen 5"):
            defeats+=1
            capture(f"loss-{fight}")
            if fight==length:
                capture(f"final-loss-{defeats}")
            if fixture.continues is not None and defeats>fixture.continues:
                break
            if fixture.pro_partner and defeats>20:
                raise ValueError("Stopped the trained partner rehearsal after 20 continues")
            if fixture in (RUNS["boss-easy"],RUNS["boss-solo"]) and defeats>CLEAR_RETRIES:
                raise ValueError(f"Stopped the Boss Duo clear rehearsal after {CLEAR_RETRIES} retries")
            confirm()
            wait(rf"play: continue fight {fight} after game {scene-visits}")
            scene+=1
            damage=(0,0)
            continue
        if fight==length:
            if not last.startswith("play: screen 4"):
                raise ValueError("Missing finale result")
            break
        visits+=1
        if os.getenv("COOP_CAPTURE") and visits in (1,2):
            if visits==2:
                resize(864)
            time.sleep(.45)
            capture(f"room-title-{visits}")
        wait("sanctuary: movement ready",visits)
        if audio:
            # SDL writes 48 kHz stereo float samples to our isolated disk sink.
            # Check the last half-second of the reveal before anyone moves.
            with mix_path.open("rb") as mix:
                mix.seek(-192000, 2)
                samples=memoryview(mix.read()).cast("f")
                if max(map(abs,samples))<.0001:
                    raise ValueError(f"Silent room reveal on visit {visits}")
        time.sleep(.6)
        capture(f"rest-{fight}")
        if visits==2 and os.getenv("COOP_CAPTURE"):
            resize(1152)
        if length==25 and fight in (13,24):
            press("q",hold=.6,during=lambda: capture(f"roster-{fight}"))
        if fight==3 and os.getenv("COOP_TEST_SCOUT")=="1":
            jump="f" if fixture.solo else "j"
            def browse():
                capture("roster-3")
                press(jump)
                capture("upcoming-duo")
                press(jump)
                capture("previous-duo")
            before=log().count("sanctuary: votes ")
            press("q" if fixture.solo else "o",hold=.5,during=browse)
            if log().count("sanctuary: votes ")!=before:
                raise ValueError("Guide changed a vote")
        hearts = int(re.findall(rf"sanctuary: visit {visits} before fight \d+ hearts (\d+)",log())[-1])
        heal=hearts>0
        if heal:
            agreements=log().count("sanctuary: votes 1 1 ")
            press("f")
            if not fixture.solo:
                press("j")
            wait("sanctuary: votes 1 1 ",agreements+1)
        if audio:
            portal_start = mix_path.stat().st_size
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
    if audio:
        verify_room_music(log(), visits)
    if os.getenv("COOP_CAPTURE"):
        capture("outcome")
        resize(864)
        capture("outcome-narrow")
        press("q",hold=.5,during=lambda: capture("recap-narrow"))
        resize(1152)
    def recap():
        capture("recap")
        for page in range((length-1)//7,0,-1):
            press("a")
            capture("recap-first" if page==1 else f"recap-{page}")
    press("q",hold=.5,during=recap)
    if fight!=length or visits!=length-1:
        raise ValueError(f"Stopped before the last fight at {fight}")
    for seat in ("0","1"):
        report=session_log(root/seat)
        if (report.count("desyncs 0 result completed")!=scene or
                report.count("score: game ")!=scene-visits or
                report.count("sanctuary: portal visit ")!=length-1):
            raise ValueError("Unexpected completed scene count")
    audit_progress(root,scene,fixture)
    check_finale_reports(root,fixture)
    print(f"Verified {scene} scenes, {visits} visits, {defeats} team losses",flush=True)
    return scene


def fresh_matchup(seed):
    return {33812:(28,4,2,1),4:(8,17,5,1)}[seed]


def verify_fresh_start(log,scenes,length=7,seed=33812):
    # The room counts battles and visits. The retry ballot counts battles only.
    visits=length-1
    hearts={7:2,13:3,25:5}[length]
    restart=f"play: retry after game {scenes-visits}"
    stage,a,b,level=fresh_matchup(seed)
    opening=f"classic: seed {seed} game {scenes+1} fight 1/{length} stage {stage} pair {a} {b} level {level} hearts {hearts}"
    if log.count("play: retry after game ")!=1 or opening not in log.partition(restart+"\n")[2].splitlines():
        raise ValueError("Expected a single fresh Run after confirmation")


def exercise_new_run(root,scenes,wait_for,press,capture,solo,length=7,seed=33812):
    def logs():
        return [session_log(root/s) for s in ("0","1")]
    if "play: screen 4 ballot " not in logs()[0]:
        raise ValueError("Missing victory before New Run")
    press("f")
    if not solo:
        time.sleep(.6)
        capture("one-ready")
        if any("play: retry after game " in log for log in logs()):
            raise ValueError("Only P1 agreed to a new Run")
        press("j")
    start=f"classic: seed {seed} "
    wait_for(lambda: all(start in log for log in logs()),"new Classic Run",60)
    for log in logs():
        verify_fresh_start(log,scenes,length,seed)
    wait_for(lambda: "online frame 150 wall" in logs()[0].partition(start)[2],
             "fresh opener",60)
    capture("new-run")


def check_finale_reports(root,fixture,*,archived=False):
    if fixture.finale=="Elite":
        return
    # Older Hard rehearsals predate rival reports. Never skip a partial pair.
    if archived and fixture.difficulty=="hard" and not any(
            "finale: scene " in session_log(root/s) for s in ("0","1")):
        print("Legacy rehearsal without rival reports")
        return
    pair=fixture.route[-1][1:3]
    verify_finales(root,fixture.length,pair,fixture.stocks(fixture.length,*pair)[2:])


def verify_finales(root,number,pair,stocks):
    """Check both views of every optional ending against the two replay ports."""
    for seat in ("0","1"):
        folder=root/seat
        log=session_log(folder)
        scenes=re.findall(rf"^classic: seed \d+ game (\d+) fight {number}/{number} ",log,re.M)
        expected=[]
        best=0
        for attempt,scene in enumerate(scenes,1):
            data=(folder/f"Encounter-{int(scene):03}.slp").read_bytes()
            order=setup(data)[1:3]
            if set(order)!=set(pair):
                raise ValueError("Changed finale opponents")
            battle=frames(data)
            ports=[2+order.index(fighter) for fighter in pair]
            start=min(battle)[0]
            if tuple(battle[start,p].stocks for p in ports)!=stocks:
                raise ValueError("Incorrect stock reset")
            a,b=(battle[max(k for k in battle if k[1]==p)].stocks for p in ports)
            total=sum(stocks)
            taken=total-a-b
            if final_players(battle)!=(None,None) and taken!=total:
                raise ValueError("A finale win left a rival standing")
            best=max(best,taken)
            expected.append(f"finale: scene {scene} try {attempt} left {a} {b} taken {taken}/{total} best {best}")
        if not scenes or re.findall(r"^finale: scene .*",log,re.M)!=expected:
            raise ValueError(f"Incorrect finale results on seat {seat}, expected {expected}")


def confirmed_history(root):
    """Check all campaign decisions, even across split Windows logs."""
    logs = [session_log(root / s) for s in ("0", "1")]
    pattern = (r"^(?:classic: seed|themed:|coop: game|coop: next|challenge:|goal:|score:|"
               r"sanctuary: (?:visit|portal)|play: continue|journey: (?:step|win|balance|effects))[^\r\n]*")
    split=r"^(journey: step \d+ ballot \d+ split pick )([0-4]) "
    def decisions(log):
        # ReportGame p[6] can still show one stock on the last KO. The
        # confirmed outcome uses p[1]. Keep every other field and require
        # the final zero stocks to match the replay in verify_survivors.
        # A split logs each seat's own choice. Keep the ballot, remaining
        # resources and matchup identical, including the eventual agreement.
        rows=[re.sub(split,r"\g<1>- ",row)
              for row in re.findall(pattern,log,re.M)]
        return [re.sub(r"^(coop: game \d+ port [01] stocks 0 sync )[01]( percent 0)$",
                       r"\g<1>-\2",row) for row in rows]
    if decisions(logs[0])!=decisions(logs[1]):
        raise ValueError("Seats disagree on the confirmed campaign history")
    choices=[re.findall(split,log,re.M) for log in logs]
    if any(a==b for a,b in zip(*choices,strict=True)):
        raise ValueError("Identical picks logged as a split vote")
    return logs[0]


def eligible(goal, opening, final, elapsed):
    """Independent boundary checks for the goals on the frozen routes."""
    if goal=="Guard P2":
        return final[1] is not None and final[1]-opening[1]<=25
    if None in final:
        return False
    gain=[max(0,b-a) for a,b in zip(opening,final)]
    return {
        "Stand Together": True,
        "Fast Friends": 0 < elapsed <= 3600,
        "Cover Me": min(gain)<=10,
        "Double Guard": max(gain)<=40,
        "Stay Close": abs(gain[0]-gain[1])<=15,
    }[goal]


def verify_results(log,losses,won):
    expected=["5"]*losses+(["4"] if won else [])
    if re.findall(r"^play: screen ([45]) ballot",log,re.M)!=expected:
        raise ValueError("Unexpected sequence of victory and defeat screens")


def verify_survivors(log,scene,battle):
    team=re.findall(rf"coop: game {scene} port [01] stocks (\d+) sync \d+ percent (\d+)",log)
    result=final_players(battle)
    if team!=[("0","0") if d is None else ("1",str(d)) for d in result]:
        raise ValueError(f"Partner result differs from the replay in scene {scene}")
    return result


def check_ending(fixture,retries,won,stopped=False):
    if stopped:
        if fixture not in (RUNS["boss-easy"],RUNS["boss-solo"]) or retries!=CLEAR_RETRIES or won:
            raise ValueError("Expected a stopped Boss Duo loss at the rehearsal limit")
    elif ((fixture.continues is not None and retries>fixture.continues) or
          (not won and retries!=fixture.continues)):
        raise ValueError("Unexpected end of Run or continue count")


def audit_progress(root, count, fixture, *, stopped=False):
    """Reconstruct the whole Run from each seat, including KOs and visits."""
    log=confirmed_history(root)
    carries=re.findall(r"coop: next A (\d+) B (\d+) hearts (\d+)",log)
    length = fixture.length
    fight, visits, hearts, losses = 1, 0, fixture.hearts, 0
    attempts = []
    duos = re.findall(r"^themed: game (\d+) (.+?) level (\d+)$",log,re.M)
    expected_duos = []
    goals=expected_goals(fixture)
    themed=fixture.lineup=="Themed"
    teams=DUOS if themed else {}
    if themed and length==25:
        teams={**DUOS,12:"Royal Blades",15:"Heavyweights",18:"Bros. Reunion",
               21:"Double Voltage",24:"Across Time"}
    expected_receipts=[]
    earned=played=0
    pending=None
    for scene in range(1,count+1):
        name=f"Encounter-{scene:03}.slp"
        data=(root/"0"/name).read_bytes()
        check_team_slots(data,solo=fixture.solo,pro_partner=fixture.pro_partner)
        check_team_slots((root/"1"/name).read_bytes(),solo=fixture.solo,pro_partner=fixture.pro_partner)
        if setup(data)[0]==85:
            if pending is None or fight==length:
                raise ValueError("Unscheduled Rest")
            room=frames(data)
            if tuple(room[min(room)[0],i].damage for i in (0,1))!=pending:
                raise ValueError("Wrong starting damage in Rest")
            spent=int(hearts>0)
            hearts-=spent
            if visits>=len(carries) or tuple(map(int,carries[visits]))!=(0 if spent else pending[0],pending[1],hearts):
                raise ValueError("Wrong portal receipt")
            pending=None
            visits+=1
            fight+=1
            continue
        if pending is not None or not re.search(
                rf"classic: seed 33811 game {scene} fight {fight}/{length} .* hearts {hearts}$",log,re.M):
            raise ValueError(f"Missing Rest or incorrect Heart balance at fight {fight}")
        _,a,b,level,_=setup(data)
        names=[name for n,name,_ in duos if int(n)==scene]
        attempts.append((fight,a,b,names[0] if names else None))
        if fight in teams:
            expected_duos.append((str(scene),teams[fight],str(level)))
        attackers={}
        battle=frames(data,attackers=attackers)
        result=verify_survivors(log,scene,battle)
        if fight in goals:
            goal=goals[fight]
            report=re.search(rf"^goal: game {scene} frames (\d+) progress (\d+)/(\d+)",log,re.M)
            if not report:
                raise ValueError(f"Missing goal frames in scene {scene}")
            if int(report[1])!=max(battle)[0]+133:
                raise ValueError(f"Goal clock differs from replay in scene {scene}")
            opening=tuple(battle[min(battle)[0],p].damage for p in (0,1))
            if fixture.goals=="Doubles" and result!=(None,None):
                met, detail=doubles_result(goal,battle,attackers)
                if not log.startswith(" "+detail+"\n",report.end()):
                    raise ValueError(f"Unexpected Doubles result for fight {fight}")
            else:
                met=result!=(None,None) and eligible(goal,opening,result,int(report[1]))
            played+=int(result!=(None,None))
            earned+=int(met)
            hearts+=int(met)
            if (int(report[2]),int(report[3]))!=(earned,played):
                raise ValueError(f"Incorrect goal progress in scene {scene}")
            verdict="open" if result==(None,None) else "earned" if met else "missed"
            expected_receipts.append(f"game {scene} {goal} {verdict} hearts {hearts} total {earned}")
        if result==(None,None):
            losses+=1
            continue
        pending=tuple(100 if d is None else d for d in result)
    if re.findall(r"^challenge: (.+)$",log,re.M)!=expected_receipts:
        raise ValueError("Unexpected, missing or duplicate Heart payout")
    retries=losses-int(pending is None)
    check_ending(fixture,retries,pending is not None,stopped)
    if fight!=length or visits!=length-1 or len(carries)!=visits or count!=length*2-1+retries:
        raise ValueError(f"Did not reach the end of a {length}-fight Run")
    if duos!=expected_duos:
        raise ValueError("Named team or level does not match the replay")
    verify_results(log,losses,pending is not None)
    fighters = verify_roster(attempts,length,themed=themed)
    if fixture.pro_partner:
        from pro_replay import check_trained_records
        check_trained_records(root,attempts)
    print(f"Verified {fighters} different opponents, {len(duos)} named team appearances and {earned}/{played} goals",flush=True)


if __name__ == "__main__":
    # Recheck a saved rehearsal without opening a display or starting a match.
    import argparse
    from pathlib import Path
    from arena_window import verify_pair, verify_scores

    parser=argparse.ArgumentParser(description="Recheck an isolated Classic rehearsal")
    parser.add_argument("folder",type=Path)
    parser.add_argument("--stopped",action="store_true",help="Require a Boss Duo loss at the test limit")
    args=parser.parse_args()
    directory=args.folder
    history = session_log(directory / "0")
    total = history.count("desyncs 0 result completed")
    fixture = fixture_for(history)
    audit_progress(directory, total, fixture, stopped=args.stopped)
    check_finale_reports(directory,fixture,archived=True)
    if fixture in (RUNS["boss-easy"],RUNS["boss-solo"]) and not args.stopped:
        for seat in ("0","1"):
            verify_fresh_start(session_log(directory/seat),total)
        print("Verified a single fresh Run on both clients")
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
            audit_battle(directory,index,rooms+1,opening,verify_pair,fixture)
            if index<total and setup((directory/"0"/f"Encounter-{index+1:03}.slp").read_bytes())[0]!=85:
                if f"play: continue fight {rooms+1} after game {index-rooms}" not in history:
                    raise ValueError("Missing continue after the lost attempt")
            opening = (0, 0)
    verify_scores(directory,total,classic=True,visits=True)
    label="VERIFIED STOPPED LOSS" if args.stopped else "PASS"
    print(f"{label} two recordings, {total-rooms} attempts and {rooms} portal visits")
