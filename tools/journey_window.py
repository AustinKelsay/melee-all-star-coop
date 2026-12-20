"""Test only. Drive two private clients using window input and audit both recordings."""
import os
import re
import time
from array import array
from dataclasses import replace

from arena_replay import frames, session_log
from classic_opener import setup
from full_classic import (PAIRED_RETRIES, RUNS, audit_battle, check_finale_reports, check_team_slots,
                          confirmed_history, eligible, fresh_matchup, verify_ai, verify_survivors,
                          verify_results, verify_room_music)

# The three alternate encounters on the 33811 short route.
TRIALS = {2:(3,11,0,2), 4:(28,17,24,4), 6:(8,8,7,7)}
GOALS = {1:"Fast Friends", 2:"Cover Me", 4:"Stand Together", 5:"Cover Me", 6:"Stay Close"}


# Frozen expectations from the public 33811 previews. On the long routes
# turn goals off to test Trial rewards and an economy with no goal income.
TRIALS_13 = {2:(3,24,17,2), 6:(28,1,5,5), 10:(28,4,15,5), 12:(8,2,20,7)}
EVENTS_25 = {2:(3,14,21,2), 16:(8,16,4,5), 20:(28,17,14,5), 24:(28,1,5,7)}
# Each entry is the actual button choice and expected receipt. Future stock
# changes after purchases, including duplicates turning into meals or Hearts.
STOPS_25 = {
    2:(1,"coins"), 4:(1,"titan"), 6:(0,"purse"), 8:(1,"glass"), 10:(0,"wind"),
    12:(1,"spirit"), 14:(0,"meal"), 16:(0,"charm"), 18:(1,"bond"),
    20:(0,"heart"), 22:(1,"heart"), 24:(1,"heart"),
}
UPGRADES = {"tea":1,"purse":2,"wind":4,"bond":8,"spirit":16,"seed":32,"charm":64,"bell":128,
            "spark":256,"glass":512,"titan":1024,"berserk":2048}


def rogue_win(fight,bounty_fight,met,wallet,owned,result):
    """Independent accounting from the last replay frame before any healing."""
    def has(item):
        return bool(owned & UPGRADES[item])
    bounty=2 if bounty_fight else 0
    gain=(3 if fight==1 else 1)+2*int(met)+int(has("purse"))+bounty
    charm=min(wallet+gain,4)*5 if has("charm") else 0
    rescue=25 if has("bell") and None in result else 0
    heal=charm+rescue+(10 if has("tea") else 0)+(15 if has("spirit") and None not in result else 0)
    revived=(60 if has("wind") else 100)-rescue
    pending=tuple(max(0,d-heal) if d is not None else revived for d in result)
    return gain,bounty,charm,rescue,pending


def split_stop(solo, fight, event, coins):
    # The cheaper shop item costs 3. If Save is the only valid choice, pressing
    # A on either item cannot produce a second vote for the split test.
    if solo or (not event and coins<3):
        return False
    return fight==1 or (not event and fight==3)


# Spend the first two Hearts, pass twice and buy the replacement before
# fight six. Seed 3 originally deals Shared Heart in its last shop.
LAST_SHOP = replace(RUNS["boss-easy"],seed=3,goals="Off",finale="Elite",route=(
    (28,3,8,1),(31,16,4,1),(3,1,5,3),(8,25,22,3),
    (31,6,10,4),(28,2,20,6),(32,0,9,6)))


def journey_fixture(name,mode):
    if mode=="roguelike" and name=="boss-easy" and os.getenv("COOP_TEST_LAST_SHOP")=="1":
        return LAST_SHOP
    if name=="native":
        return replace(RUNS["boss-easy"],paired=True)
    fixture=RUNS[name]
    if name=="boss-solo" and os.getenv("COOP_TEST_LIVE_RUN")=="1":
        fixture=replace(fixture,assisted=False)
    if fixture.length==13:
        levels=(1,1,2,2,2,4,3,3,5,4,5,6,6)
        route=tuple((*fight[:3],level) for fight,level in zip(fixture.route,levels,strict=True))
        fixture=replace(fixture,route=route)
    if fixture.length>7:
        return replace(fixture,difficulty="easy",continues=None,goals="Off",ai="vanilla")
    if os.environ.get("COOP_TEST_ELITE")=="1":
        fixture=replace(fixture,finale="Elite")
    if mode=="roguelike" and os.getenv("COOP_TEST_POOR")=="1":
        fixture=replace(fixture,goals="Off")
    return fixture


def paired_roads(mode,last):
    # Compare both final offers without skipping the Captain earlier on.
    if last not in ("left","right"):
        raise ValueError("Choose COOP_TEST_LAST_FORK=left or right")
    return {2:int(mode=="adventure"),4:1,6:int(last=="right")}


def paired_stages(fixture,alternates,pool):
    """The featured pairings are identical across the three stage pools."""
    if pool=="curated":
        return fixture,alternates
    if pool=="home":
        stages,branches=(28,8,28,3,31,3,32),{2:31,4:8,6:8}
    elif pool=="competitive":
        stages,branches=(8,31,3,32,28,3,32),{2:32,4:31,6:8}
    else:
        raise ValueError("Choose STAGES=curated, home or competitive")
    route=tuple((stage,*plan[1:]) for stage,plan in zip(stages,fixture.route,strict=True))
    return replace(fixture,route=route),{n:(stage,*alternates[n][1:]) for n,stage in branches.items()}


def retry_allowed(fixture,losses,consecutive):
    # The paired script only taps the C stick against full-health opponents
    # after the opener. Bound each fight separately so a long Captain series
    # cannot silently prevent a later Gauntlet retry. The game is unchanged.
    if fixture.paired:
        return consecutive<=PAIRED_RETRIES
    return losses<=(max(5,fixture.length//2) if fixture.assisted else 16)


def selected_route(fixture,roads,alternates,mode):
    route=tuple(alternates[n] if roads.get(n) else f for n,f in enumerate(fixture.route,1))
    captains=tuple(n for n,road in roads.items() if road and (n%8 in (4,6) if mode=="adventure" else n%6==4))
    return replace(fixture,route=route,captains=captains)


def adventure_prize(fight,road,off,met):
    """Expected payout from the confirmed fight alone, before the next fork."""
    if not road:
        return int(met),0
    clear=int(off or met)
    if fight%8==0:
        return 0,clear
    return clear+{2:0,4:1,6:2}[fight%8],0


def run_command(name,campaign):
    if name=="pro-solo":
        if campaign or os.getenv("FIGHT") or os.getenv("SELECT") in ("native","doubles"):
            raise ValueError("The Pro partner rehearsal uses the full First route from the Solo grid")
        return "make -s solo SELECT=grid ROUTE=first AI=adaptive PARTNER=pro"
    if os.getenv("COOP_TEST_LIVE_RUN")=="1":
        if name!="boss-solo" or campaign not in ("adventure","roguelike"):
            raise ValueError("Use boss-solo with COOP_TEST_JOURNEY=adventure or roguelike")
        conflict=("PRACTICE","COOP_PRACTICE","COOP_FULL_REHEARSAL","COOP_SOLO_REHEARSAL",
                  "COOP_FINALE_REHEARSAL","COOP_TEST_POOR","COOP_TEST_LAST_SHOP","COOP_TEST_DESKTOP",
                  "COOP_TEST_SELECT","COOP_TEST_SWEEP")
        if (any(os.getenv(flag)=="1" for flag in conflict) or os.getenv("FIGHT") or
                os.getenv("SELECT") in ("native","doubles")):
            raise ValueError("The ordinary Solo check needs a full player Run from the grid without assists")
        ending=" FINALE=elite" if os.getenv("COOP_TEST_ELITE")=="1" else ""
        return f"make -s solo PARTNER=cpu SELECT=grid MODE={campaign} ROUTE=boss{ending}"
    run=journey_fixture(name,campaign) if campaign else RUNS[name]
    return (f"make -s classic LENGTH={run.length} DIFFICULTY={run.difficulty} "
            f"FINALE={run.finale.split()[0].lower()} SEED={run.seed} PRACTICE=1 "
            f"GOALS={run.goals.lower()} LINEUP=themed STAGES=curated AI={run.ai} ITEMS=curated "
            f"SANCTUARY=walk COOP_FULL_REHEARSAL=1 COOP_SOLO_REHEARSAL={int(run.solo)}")


def verify_shop_sound(raw):
    """The isolated Linux menu should produce exactly one cancel cue."""
    # SDL disk sink, 48 kHz stereo float. The host cancel tone is 590 Hz
    # for 55 ms. Bound both duration and cycles to reject a second press,
    # a navigation tick or an accidental purchase confirmation.
    samples=array("f",raw)
    left=samples[::2]
    active=[i for i,sample in enumerate(left) if sample]
    span=active[-1]-active[0]+1 if active else 0
    cycles=sum(a<=0<b for a,b in zip(left,left[1:]))
    if left!=samples[1::2] or abs(span-2640)>2 or cycles!=33:
        raise ValueError(f"Expected one shop cancel sound, got {span} active frames and {cycles} cycles")


def verify_battle_controls(horizontal,cstick,solo,*,from_left=False):
    toward_center=1 if from_left else -1
    for player in range(1 if solo else 2):
        if not any(value*toward_center>.5 and port==player for (_,port),value in horizontal.items()):
            raise ValueError(f"No inward P{player+1} movement in battle")
        if not any(value<-.5 and port==player for (_,port),value in cstick.items()):
            raise ValueError(f"No P{player+1} C-stick attack input in battle")


def verify_paired_controls(horizontal,cstick,bookends,*,from_left):
    """Both windows must attack separately before the last confirmed frame."""
    if not bookends:
        raise ValueError("No input finalization evidence")
    stable=bookends[max(bookends)]
    moves={k:v for k,v in horizontal.items() if k[0]<=stable}
    attacks={(f,p):v for (f,p),v in cstick.items()
             if f<=stable and cstick.get((f,1-p),-1)>=-.5}
    verify_battle_controls(moves,attacks,False,from_left=from_left)


def check_pairing(actual,expected):
    stage,a,b,left,right=actual
    if stage!=expected[0] or sorted((a,b))!=sorted(expected[1:3]) or (left,right)!=(expected[3],)*2:
        raise ValueError(f"Expected stage, opponents and level {expected}, got {actual}")


def player_frames(data,horizontal,solo):
    cstick={}
    battle=frames(data,cstick)
    verify_battle_controls(horizontal,cstick,solo,from_left=battle[min(battle)].x<0)
    return battle


def verify_income(log,mode,rooms):
    # Only the win immediately preceding each visit can award income.
    payments=re.findall(r"^journey: win (\d+) (income|prize) ",log,re.M)
    expected=[(str(scene-1),"income" if mode=="roguelike" else "prize") for scene in rooms]
    if payments!=expected:
        raise ValueError(f"Expected rewards from scenes {expected}, got {payments}")


def audit_fight(root,scene,fight,damage,compare,fixture):
    horizontal=audit_battle(root,scene,fight,damage,compare,fixture)
    data=(root/"0"/f"Encounter-{scene:03}.slp").read_bytes()
    if fixture.assisted:
        return frames(data)
    battle=player_frames(data,horizontal,fixture.solo)
    print(f"Verified scene {scene} on both seats with player inputs and 0% opponents",flush=True)
    return battle


def play_battle(start,scene,log,wait_for,press,capture,solo,*,from_left=False,windows=None):
    def current():
        history=log()
        if "coop: interrupted" in history:
            raise ValueError(f"Lost the local peer during fight scene {scene}")
        return history.partition(start)[2]
    wait_for(lambda: "online frame 150 wall" in current(),"live movement",120)
    # On the featured route the grid team starts left of center.
    # The desktop roster check uses the opposite team color and side.
    if f"score: game {scene} " in current():
        raise ValueError(f"Fight scene {scene} ended before the first input")
    def tap(first,second):
        if windows:
            # Each peer uses the local P1 key map. The two windows take
            # turns receiving keyboard focus in the private display.
            press(first,title=windows[0],hold=.14)
            if f"score: game {scene} " not in current():
                press(second,title=windows[1],hold=.14)
        elif solo:
            press(first,hold=.14)
        else:
            couch={"a":"Left","d":"Right","1":"7","2":"8","3":"9"}
            press(first,couch[second],hold=.14)
    inward="d" if from_left else "a"
    tap(inward,inward)
    if windows:
        for seat,title in enumerate(windows):
            capture(f"manual-fight-{scene}-p{seat+1}",title)
    else:
        capture(f"manual-fight-{scene}")
    # Short C-stick inputs use normal controls and cannot also vote at a fork.
    start_time=time.monotonic()
    side="2" if from_left else "1"
    moves=(("3","3"),(side,"3"),("3",side),("4","3"))
    if solo:
        # Repeating a forward smash can carry P1 all the way to one ledge.
        # Alternate directions using only ordinary C-stick inputs.
        reverse="1" if from_left else "2"
        moves+=(("3","3"),(reverse,"3"),("3",reverse),("4","3"))
    index=0
    while f"score: game {scene} " not in current():
        if time.monotonic()-start_time>480:
            raise ValueError(f"Ordinary fight scene {scene} did not finish")
        tap(*moves[index%len(moves)])
        index+=1


def exercise_journey(root, mode, wait_for, press, confirm, capture, resize, compare,
                     solo, host, guest, name, release_over=None):
    native=host is not None
    rogue=mode=="roguelike"
    fixture=journey_fixture(name,mode)
    full_pair=native and os.getenv("COOP_TEST_NATIVE_RUN")=="1"
    trials={7:TRIALS,13:TRIALS_13,25:EVENTS_25}[fixture.length]
    if full_pair:
        fixture,trials=paired_stages(fixture,trials,os.getenv("STAGES","curated"))
    last_shop=fixture is LAST_SHOP
    forge=os.getenv("COOP_TEST_FORGE")
    if forge and (forge not in ("charm","bell") or not rogue or last_shop or fixture.length!=7):
        raise ValueError("Choose charm or bell on the featured short Roguelike route")
    if full_pair:
        roads=paired_roads(mode,os.getenv("COOP_TEST_LAST_FORK","right"))
    elif last_shop:
        roads={2:0,4:0,6:0}
    elif fixture.length==7:
        roads={2:int(not solo),4:int(solo),6:int(not solo)}
        if rogue and (native or fixture.goals=="Off"):
            roads[2]=0
        if forge:
            roads[2],roads[4]=0,1
    else:
        roads={n:int(n in trials) for n in range(2,fixture.length,2)}
    fixture=selected_route(fixture,roads,trials,mode)
    route=fixture.route
    seats=("0","1")
    rooms=[]
    scene=fight=ballot=1
    hearts=fixture.hearts
    damage=(0,0)
    losses=consecutive=earned=0
    coins=income=owned=seed_wins=0

    def has(item):
        return bool(owned & UPGRADES[item])

    def log(s="0"):
        return session_log(root/s)

    def wait(pattern, count=1, both=False, timeout=None):
        def found():
            for s in (seats if both else ("0",)):
                history=log(s)
                if "coop: interrupted" in history or "journey: choice evidence mismatch" in history:
                    raise ValueError(f"Interrupted on seat {s}")
                if len(re.findall(pattern,history))<count:
                    return False
            return True
        wait_for(found, pattern, timeout or (360 if native else 150))

    def record(s="0"):
        return (root/s/f"Encounter-{scene:03}.slp").read_bytes()

    def settled():
        wait_for(lambda: all((root/s/f"Encounter-{scene:03}.slp").is_file() for s in seats),"both replays")
        time.sleep(.5)

    def move(right=True):
        press("d" if right else "a",title=host)
        if not solo:
            press(("d" if right else "a") if native else ("Right" if right else "Left"),title=guest)

    def reject_purchase(label):
        capture(label+"-before",host)
        mix=root/"0/mix.raw"
        for i,key in enumerate(("f",) if solo else ("f","f" if native else "j")):
            audit=os.getenv("COOP_TEST_AUDIO")=="1" and not native
            if audit:
                start=mix.stat().st_size
            press(key,title=guest if i else host,hold=.22,
                  during=None if i else lambda: capture(label,host))
            if audit:
                with mix.open("rb") as recording:
                    recording.seek(start)
                    verify_shop_sound(recording.read())
                print(f"Verified one rejection tone for P{i+1} at {label}",flush=True)

    def balance(b):
        if rogue:
            wait(rf"journey: balance ballot {b} coins {coins} earned {income} upgrades {owned} seed wins {seed_wins}\b",both=True)

    def release_guide(label, forbidden):
        release_over("q","f",label+"-release","j" if not solo and not native else None,title=host)
        if native:
            release_over("q","f",label+"-guest-release",title=guest)
        if any(forbidden in log(s) for s in seats):
            raise ValueError(f"Guide release triggered a choice at {label}")
        capture(label+"-restored",host)

    def decision(step, pick, label, split=False, premium=5):
        nonlocal ballot
        wait(f"play: screen 7 ballot {ballot}\\b",both=native)
        time.sleep(.65)
        capture(label,host)
        if not native and (fight in (1,3,5) or step!=1) and os.getenv("COOP_CAPTURE"):
            resize(864)
            capture(label+"-narrow")
            resize(1152)
        if (fight==1 and step==1) or (rogue and step>1):
            def inspect():
                capture(label+"-guide",host)
                if rogue:
                    press("d",title=host)
                    capture(label+"-map",host)
                    if not native and os.getenv("COOP_CAPTURE") and fight in (3,5):
                        resize(864)
                        capture(label+"-map-narrow",host)
                        resize(1152)
                press("f",title=host)  # browse shortcut cannot commit a pick
            press("q",title=host,hold=.45,during=inspect)
            if f"journey: step {step} ballot {ballot} " in log():
                raise ValueError("Guide accidentally committed a choice")
        if release_over and fight==1:
            release_guide(label,f"journey: step {step} ballot {ballot} ")
        if step==2 and coins<premium:
            # With no affordable item, wrap from Save past Reroll.
            if coins<3:
                move()
                move()
            move()
            reject_purchase(label+"-unaffordable")
            if f"journey: step {step} ballot {ballot} " in log():
                raise ValueError("Purchased an unaffordable item")
            move(False)
            if coins<3:
                reject_purchase(label+"-save-only")
                if any(f"journey: step {step} ballot {ballot} " in log(s) for s in seats):
                    raise ValueError("Spent coins when the only valid option was Save")
        if split:
            if step==2:
                press("a",title=host)  # Skip Reroll to split on Save.
            press("d" if step!=2 else "a",title=host)
            press("f",title=host)
            capture(label+"-locked",guest)
            # Only the shared display can withdraw. Attempting Back after a
            # private vote must keep that vote final on both computers.
            press("g",title=host)
            if native:
                capture(label+"-committed",host)
            else:
                if step==2:
                    press("d",title=host)
                press("d" if step==2 else "a",title=host)
                capture(label+"-withdrawn",host)
                # P2 readies before P1 this time, then also changes their mind.
                press("j",title=guest)
                capture(label+"-p2-ready",guest)
                press("k",title=guest)
                if step==2:
                    press("Left",title=guest)
                press("Left" if step==2 else "Right",title=guest)
                capture(label+"-new-picks",host)
                if any(f"journey: step {step} ballot {ballot} " in log(s) for s in seats):
                    raise ValueError("A withdrawn choice was committed before agreement")
                press("f",title=host)
            press("f" if native else "j",title=guest)
            wait(f"journey: step {step} ballot {ballot} split ",both=True)
            balance(ballot)
            ballot+=1
            wait(f"play: screen 7 ballot {ballot}\\b",both=native)
            time.sleep(.5)
            capture(label+"-split",host)
        if step==2 and pick==3:
            move(False)
            move(False)
        elif pick:
            move(pick==1)
        capture(label+"-choice",guest)
        confirm()
        wait(f"journey: step {step} ballot {ballot} agreed pick {pick} ",both=True)
        ballot+=1

    while True:
        wait(rf"classic: seed {fixture.seed} game {scene} fight {fight}/{fixture.length} .* hearts {hearts}\b",both=True)
        print(f"{mode} / scene {scene} / fight {fight} / opening {damage} / Hearts {hearts}",flush=True)
        if not fixture.assisted:
            play_battle(f"classic: seed {fixture.seed} game {scene} fight {fight}/",scene,
                        log,wait_for,press,capture,solo,from_left=True)
        elif fight in (2,4,6,fixture.length):
            wait_for(lambda: re.search(rf"classic: seed {fixture.seed} game {scene} .*?(?:online frame 180 wall|score: game {scene} )",log(),re.S),
                     "battle action",150)
            if f"score: game {scene} " not in log():
                capture(f"battle-{scene}",host)
        wait(rf"score: game {scene} ",both=True,timeout=360 if native or fight==fixture.length or fight in fixture.captains else 150)
        settled()
        battle=audit_fight(root,scene,fight,damage,compare,fixture)
        result=verify_survivors(log(),scene,battle)
        if native and not full_pair and fight==2:
            break
        if full_pair and fight==fixture.length:
            # A full native rehearsal stops after the first Boss Duo result.
            # Check either result against the real ports, including a loss.
            won=result!=(None,None)
            wait("play: screen 4 ballot 0" if won else f"play: screen 5 ballot {scene-len(rooms)}",both=True)
            for seat in seats:
                verify_results(log(seat),losses+int(not won),won)
            check_finale_reports(root,fixture)
            capture("final-result",guest)
            press("q",title=guest,hold=.5,during=lambda: capture("review",guest))
            print("Verified paired Boss Duo "+("win" if won else "loss"),flush=True)
            break
        if result==(None,None):
            losses+=1
            consecutive+=1
            if not retry_allowed(fixture,losses,consecutive):
                raise ValueError(f"Exceeded test retry budget at fight {fight} after {consecutive} consecutive losses")
            wait(f"play: screen 5 ballot {scene-len(rooms)}")
            capture(f"continue-{scene}",host)
            if release_over and losses==1:
                release_guide(f"continue-{scene}",f"play: continue fight {fight} after game {scene-len(rooms)}")
            confirm()
            wait(f"play: continue fight {fight} after game {scene-len(rooms)}",both=True)
            scene+=1
            damage=(0,0)
            continue
        consecutive=0
        if fight==fixture.length:
            wait("play: screen 4 ballot")
            time.sleep(.5)
            capture("victory")
            def inspect_recap():
                capture("review")
                if os.getenv("COOP_CAPTURE") and not native:
                    resize(864)
                    capture("review-narrow")
                    resize(1152)
            press("q",hold=.5,during=inspect_recap)
            if release_over:
                release_guide("victory","play: retry after game ")
            verify_results(log(),losses,True)
            check_finale_reports(root,fixture)
            if fixture.length==25 and owned!=sum(UPGRADES[item] for item in
                                                ("titan","purse","glass","wind","spirit","charm","bond")):
                raise ValueError("Expected Juggernaut, four support upgrades and the Coin Charm before the finale")
            break

        goal=GOALS.get(fight) if roads.get(fight,1) and fixture.goals!="Off" else None
        met=False
        if goal:
            met=eligible(goal,damage,result,max(battle)[0]+133)
            earned+=int(met)
        prize,recovery=(int(met),0) if rogue else adventure_prize(fight,roads.get(fight),fixture.goals=="Off",met)
        hearts+=prize
        if goal:
            verdict="earned" if met else "missed"
            wait(rf"challenge: game {scene} {goal} {verdict} hearts {hearts} total {earned}\b",both=True)
        if rogue:
            gain,bounty,charm,rescue,pending=rogue_win(fight,fight in fixture.captains,met,coins,owned,result)
            wait(rf"journey: effects {scene} bounty {bounty} charm {charm} bell {rescue}\b",both=True)
            if bounty or charm or rescue:
                print(f"Verified fight {fight} / bounty {bounty} / charm {charm} / bell {rescue} / next {pending}",flush=True)
            bloom,seed_wins=divmod(seed_wins+int(has("seed")),3)
            hearts+=bloom
            coins+=gain
            income+=gain
            wait(rf"journey: win {scene} income {gain} coins {coins} seed heart {bloom} damage {pending[0]} {pending[1]} hearts {hearts}\b",both=True)
        else:
            pending=(0,0) if recovery else tuple(d if d is not None else 100 for d in result)
            wait(rf"journey: win {scene} prize {prize} recovery {recovery} damage {pending[0]} {pending[1]} hearts {hearts}\b",both=True)
            print(f"Verified fight {fight} / Hearts +{prize} / team recovery {recovery}",flush=True)
        if fight+1 in roads:
            road=roads[fight+1]
            decision(1,road,f"fork-{fight+1}",split=not solo and fight==1)
            balance(ballot-1)
            if road==0 and not rogue:
                if (fight+1)%8==4:
                    hearts+=1
                elif (fight+1)%8==6:
                    pending=(0,0)
                else:
                    pending=tuple(max(0,d-20) for d in pending)
            stage,a,b,lv=route[fight]
            wait(rf"agreed pick {road} fight {fight+1} stage {stage} CPUs {a} {b} level {lv} goal \d+ damage {pending[0]} {pending[1]} hearts {hearts}\b",both=True)
            if rogue:
                premium=4 if not last_shop and fight in (5,7,15,19) else 5
                if last_shop:
                    pick,item=(1,"heart") if fight==5 else (3,"pass")
                elif fixture.length==25:
                    pick,item=STOPS_25[fight+1]
                elif road and fight==3:
                    pick,item=(1,"bell") if forge=="bell" else (0,"charm")
                elif road:
                    pick,item=0,{1:"heart",5:"meal"}[fight]
                elif fight==3:
                    pick,item=3,"pass"
                else:
                    pick=int(coins>=premium)
                    item=("tea","bond")[pick] if fight==1 else ("meal","berserk")[pick]
                label="event" if road else "shop"
                split=(split_stop(solo,fight,road,coins) or (last_shop and fight==5) or
                       (not solo and road and fight==3))
                decision(3 if road else 2,pick,f"{label}-{fight+1}",split=split,premium=premium)
                if not road and item!="pass":
                    coins-=premium if pick else 3
                if item in UPGRADES:
                    owned|=UPGRADES[item]
                elif item=="heart":
                    hearts+=1
                elif item=="meal":
                    pending=tuple(max(0,d-30) for d in pending)
                elif item=="coins":
                    coins+=4
                    income+=4
                balance(ballot-1)
                wait(rf"ballot {ballot-1} agreed pick \d+ fight {fight+1} .*?damage {pending[0]} {pending[1]} hearts {hearts}\b",both=True)
                items=", ".join(name for name in UPGRADES if has(name)) or "none"
                print(f"Verified stop before fight {fight+1} / coins {coins} / upgrades {items}",flush=True)
        scene+=1
        rooms.append(scene)
        visit=len(rooms)
        wait(f"sanctuary: visit {visit} before fight {fight+1} hearts {hearts}",both=True)
        wait("sanctuary: movement ready",visit,both=True)
        time.sleep(1)
        # Check the settled result separately from the next fight's goal.
        label="sanctuary" if fight==1 else f"sanctuary-{fight}"
        capture(label,host)
        if native:
            capture(label+"-guest",guest)
        if not native and os.getenv("COOP_CAPTURE") and fight in (1,2,3,4,5,6):
            resize(864)
            capture(label+"-narrow")
            resize(1152)
        if fight==1:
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
            damage=(0,max(0,pending[1]-35) if has("bond") else pending[1])
            if rogue and (fight==1 or fight==18):
                capture(f"shared-treatment-{fight}",host)
                def stats():
                    press("h",title=host)
                    capture(f"team-gear-{fight}",host)
                press("q",title=host,hold=.4,during=stats)
            hearts-=1
        else:
            damage=pending
        portal=f"sanctuary: portal visit {visit}, next fight {fight+1}"
        press("d",hold=.1,title=host,during=lambda: wait(portal,timeout=35))
        wait(portal,both=True)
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
        history=log(s)
        if (history.count("desyncs 0 result completed")!=scene or
                history.count("score: game ")!=scene-len(rooms) or
                history.count("sanctuary: portal visit ")!=len(rooms)):
            raise ValueError(f"Unexpected completed scene count on seat {s}")
        if any(x in history for x in ("record: v","trophies: first","coop: interrupted","chat: keyboard line opened")):
            raise ValueError("Unwanted credit, chat or disconnect")
    history=confirmed_history(root)
    if not native or full_pair:
        # The short paired test stops after fight two, before its next visit.
        verify_income(history,mode,rooms)
    if (root/"career").exists():
        raise ValueError("Campaign registered a Classic career")
    print(f"Verified fights {fight} / continues {losses} / rooms {len(rooms)} / goals met {earned}",flush=True)
    return scene,rooms


def exercise_fresh_fork(root,scenes,campaign,wait_for,confirm,capture,compare,fixture,press):
    seed=fixture.seed+1
    first=scenes+1
    def fresh(seat="0"):
        return session_log(root/seat).partition(f"classic: seed {seed} game {first} ")[2]
    def log():
        return session_log(root/"0")

    def recordings():
        wait_for(lambda: all((root/s/f"Encounter-{first:03}.slp").is_file() for s in ("0","1")),
                 "fresh replays",30)
        time.sleep(.5)

    if not fixture.assisted:
        # The next seed can lose its opener. Check each attempt before
        # confirming a continue. Never let a retry double the first payout.
        plan=replace(fixture,seed=seed,route=(fresh_matchup(seed),*fixture.route[1:]))
        for attempt in range(4):
            start=f"classic: seed {seed} game {first} fight 1/"
            play_battle(start,first,log,wait_for,press,capture,fixture.solo,from_left=True)
            recordings()
            battle=audit_fight(root,first,1,(0,0),compare,plan)
            if verify_survivors(log(),first,battle)!=(None,None):
                break
            if attempt==3:
                raise ValueError("No clear in four attempts at the fresh opener")
            wait_for(lambda: "play: screen 5 ballot " in fresh(),"fresh continue",30)
            confirm()
            first+=1
    wait_for(lambda: "play: screen 7 ballot 1" in fresh(),"fresh fork on the next seed",180)
    if fixture.assisted:
        recordings()
        compare(root,first,fixture.opening((0,0)))
    capture("fresh-path")
    confirm()
    wait_for(lambda: all("journey: step 1 ballot 1 agreed pick 0 " in fresh(s) for s in ("0","1")),
             "first new choice",30)
    if campaign=="roguelike":
        wait_for(lambda: all("journey: balance ballot 1 " in fresh(s) for s in ("0","1")),
                 "fresh wallet on both seats",15)
    for seat in ("0","1"):
        text=fresh(seat)
        if campaign=="roguelike":
            if "journey: balance ballot 1 coins 3 earned 3 upgrades 0 seed wins 0" not in text:
                raise ValueError("Previous purchases or coins carried over")
        elif "journey: balance ballot" in text:
            raise ValueError("Unexpected market in Adventure")
    # Stop on the way to the first room. No failed opener can pay income.
    restarted=confirmed_history(root).partition("play: retry after game ")[2]
    verify_income(restarted,campaign,[first+1])
    print(f"PASS fresh {campaign} fork with seed {seed} and reset progress",flush=True)
    return first


def verify_first_forge(history,carry):
    """Seed 1 has no opening goal. Its event equips the Charm at no cost."""
    fight=f"fight 2 stage 8 CPUs 3 12 level 2 goal 1 damage {carry[0]} {carry[1]} hearts 2"
    decisions=[line for line in history.splitlines() if line.startswith(("journey: step ","journey: balance "))]
    if decisions!=[
            f"journey: step 1 ballot 1 agreed pick 1 {fight}",
            "journey: balance ballot 1 coins 3 earned 3 upgrades 0 seed wins 0",
            f"journey: step 3 ballot 2 agreed pick 0 {fight}",
            "journey: balance ballot 2 coins 3 earned 3 upgrades 64 seed wins 0"]:
        raise ValueError(f"Wrong early Forge receipt: {decisions}")


def exercise_player_route(root, campaign, wait_for, press, confirm, capture, compare, solo, picks,
                          *, early_forge=False, pro_fork=None):
    """Use the real Solo or couch roster without Practice or CPU damage aid."""
    from classic_opener import game_start
    from partner_heart import cross_room, healed, shown, verify_switch, wait_for_display
    from pro_replay import check_trained_seats, trained_path
    switch=os.getenv("COOP_TEST_PARTNER_HEART")=="1"

    def log(seat="0"):
        return session_log(root/seat)

    def seen(pattern, seconds=120):
        wait_for(lambda: all(re.search(pattern,log(s)) for s in ("0","1")),pattern,seconds)

    def evidence(scene,matchup=None,ports=None):
        paths=[root/seat/f"Encounter-{scene:03}.slp" for seat in ("0","1")]
        wait_for(lambda: all(p.is_file() for p in paths),"finalized recordings",30)
        time.sleep(.5)
        for path in paths:
            data=path.read_bytes()
            player=game_start(data)+0x65
            first,second=data[player],data[player+0x24]
            if [first,second]!=(picks+[20] if solo else picks):
                raise ValueError("Roster coins did not match the team")
            if matchup:
                check_pairing(setup(data),matchup)
            elif setup(data)[0]!=85:
                raise ValueError("The room did not use Sanctuary")
            if data[player+1] or data[player+0x25]!=int(solo and matchup is not None and not pro_fork):
                raise ValueError("Unexpected controller type")
        if pro_fork and matchup:
            check_trained_seats(root,scene,ports or {1:(1,20,"falco")},22)
        return paths[0].read_bytes()

    seed,opener=33811,(28,2,20,1)
    if early_forge:
        seed,opener=1,(28,10,16,1)
    if pro_fork:
        seed,opener=1092,(28,13,18,1)
    seen(f"journey: {campaign.title()} seed {seed}")
    for scene in range(1,5):
        start=(f"classic: seed {seed} game {scene} fight 1/7 stage {opener[0]} "
               f"pair {opener[1]} {opener[2]} level {opener[3]} hearts 2")
        seen(start)
        play_battle(start,scene,log,wait_for,press,capture,solo,from_left=early_forge or bool(pro_fork))
        seen(f"score: game {scene} ")
        data=evidence(scene,opener)
        horizontal=compare(root,scene,(0,0,0,0))
        battle=player_frames(data,horizontal,solo)
        result=verify_survivors(log(),scene,battle)
        if result!=(None,None):
            break
        wait_for(lambda: f"play: screen 5 ballot {scene}" in log(),"ordinary retry",60)
        confirm()
        seen(f"play: continue fight 1 after game {scene}")
    else:
        raise ValueError("Did not win an ordinary opener within four attempts")
    hearts=2+int(not early_forge and not pro_fork and None not in result)
    carry=tuple(100 if d is None else d for d in result)
    wait_for(lambda: "play: screen 7 ballot 1" in log(),"first fork",90)
    time.sleep(.6)
    capture("manual-fork")
    press("q",hold=.5,during=lambda: capture("manual-guide"))
    ports=None
    if pro_fork:
        branch,matchup,carry,ports=trained_path(pro_fork,carry)
    elif campaign=="adventure" or early_forge:
        branch,matchup=1,(8,3,12,2) if early_forge else (3,3,18,2)
    else:
        branch,matchup=0,(8,6,1,1)
    if branch:
        press("d")
        if not solo:
            press("Right")
    chosen="stage {} CPUs {} {} level {}".format(*matchup)
    confirm()
    seen(f"journey: step 1 ballot 1 agreed pick {branch} fight 2 {chosen}",15)
    bond=False
    if early_forge:
        # Only the visible Solo seat renders menus. Both seats must then
        # record the same selection and balance.
        wait_for(lambda: "play: screen 7 ballot 2" in log(),"first Star Forge",20)
        time.sleep(.6)
        capture("first-forge")
        confirm()
        seen("journey: balance ballot 2 ",20)
        verify_first_forge(confirmed_history(root),carry)
        print("Verified Star Forge after one win and Coin Charm with all three coins",flush=True)
    elif campaign=="roguelike":
        wait_for(lambda: "play: screen 7 ballot 2" in log(),"real shop",20)
        capture("manual-shop")
        bond=hearts==3
        if bond:
            press("d")
            if not solo:
                press("Right")
        confirm()
        seen(f"journey: balance ballot 2 coins 0 earned {5 if bond else 3} upgrades {8 if bond else 1} seed wins 0",20)
    seen(f"sanctuary: visit 1 before fight 2 hearts {hearts}")
    seen("sanctuary: movement ready")
    time.sleep(.8)
    capture("manual-sanctuary")

    def preview(damage,label):
        wait_for(lambda: all(shown(log(s))==damage for s in ("0","1")),label,15)
        if os.getenv("COOP_CAPTURE"):
            wait_for_display(log,wait_for)
        capture(label)

    confirm()
    seen("sanctuary: votes 1 1 ",15)
    if switch:
        preview(healed(carry,0,bond),"healed-p1")
    press("g")
    if not solo:
        press("k")
    seen("sanctuary: votes 0 0 ",15)
    damage=healed(carry,int(switch),bond)
    if switch:
        preview(carry,"undone-p1")
        cross_room(log,wait_for,press)
        time.sleep(.8)
        capture("by-p2-heart")
        confirm()
        seen("sanctuary: votes 2 2 ",15)
        preview(damage,"healed-p2")
    else:
        confirm()
        wait_for(lambda: all(log(s).count("sanctuary: votes 1 1 ")==2 for s in ("0","1")),"repeated heal",15)
    capture("manual-heal")
    press("d",hold=.1,during=lambda: seen("sanctuary: portal visit 1, next fight 2",35))
    seen(f"coop: next A {damage[0]} B {damage[1]} hearts {hearts-1}",15)
    room=evidence(scene+1)
    compare(root,scene+1,carry,stocks=(1,1))
    if switch:
        states=frames(room)
        for seat in ("0","1"):
            verify_switch(log(seat),states,solo,carry,bond,hearts)
        print(f"Verified P1 heal, undo to {carry}, P2 heal to {damage}, Shared Heart {bond}",flush=True)
    fight=f"classic: seed {seed} game {scene+2} fight 2/7 "+chosen.replace("CPUs","pair")+f" hearts {hearts-1}"
    seen(fight)
    wait_for(lambda: "online frame 210 wall" in log().partition(fight)[2],"chosen fight in progress",120)
    capture("manual-second")
    if switch or early_forge or pro_fork:
        play_battle(fight,scene+2,log,wait_for,press,capture,solo,from_left=early_forge or bool(pro_fork))
        seen(f"score: game {scene+2} ")
        second=evidence(scene+2,matchup,ports)
        horizontal=compare(root,scene+2,(*damage,0,0))
        battle=player_frames(second,horizontal,solo)
        history=confirmed_history(root)
        result=verify_survivors(history,scene+2,battle)
        if early_forge:
            paid=result!=(None,None)
            verify_income(history,campaign,[scene+1]+([scene+3] if paid else []))
            if paid:
                _,_,charm,_,pending=rogue_win(2,False,None not in result,3,UPGRADES["charm"],result)
                seen(f"journey: effects {scene+2} bounty 0 charm {charm} bell 0",15)
                seen(f"journey: win {scene+2} .* damage {pending[0]} {pending[1]} hearts ",15)
                print(f"Verified early Charm recovery to {pending}",flush=True)
    for s in ("0","1"):
        style="adaptive+" if pro_fork else "competitive" if solo else "vanilla"
        verify_ai(log(s),scene,1,7,style)
        verify_ai(log(s),scene+2,2,7,style)
    if any("record: v" in log(s) or "coop: interrupted" in log(s) for s in ("0","1")) or (root/"career").exists():
        raise ValueError("Unexpected career or interruption")
    print(f"PASS ordinary {campaign} opener, retries {scene-1}, choice and heal/undo. "
          f"Next fight {damage} / Hearts {hearts-1}",flush=True)
    # Some window checks stop during the next fight, before its replay closes.
    return scene+2 if switch or early_forge or pro_fork else scene+1
