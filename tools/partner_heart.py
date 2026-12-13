"""Private desktop rehearsal for switching an agreed heal in Sanctuary."""
import re


def healed(carry,recipient,bond):
    return tuple(0 if player==recipient else max(0,damage-35) if bond else damage
                 for player,damage in enumerate(carry))


def shown(log):
    """HUD changes are sparse. Unchanged damage retains its previous value."""
    latest=[None,None]
    for player,damage in re.findall(r"^sanctuary: HUD P([12]) (\d+)",log,re.M):
        latest[int(player)-1]=int(damage)
    return tuple(latest)


def room_frame(log):
    visit=log().rsplit("sanctuary: movement ready",1)[-1]
    return max(map(int,re.findall(r"slippi: online frame (\d+) wall",visit)),default=0)


def wait_for_display(log,wait_for):
    # A software-rendered window can still show the beginning of the heal
    # when the simulated HUD reaches its target. Allow 60-90 more frames.
    target=room_frame(log)+90
    wait_for(lambda: room_frame(log)>=target,"displayed percentages",15)


def cross_room(log,wait_for,press):
    # The roster fixture starts P1 at x=-69. One logged interval (30
    # game frames) gets this fighter to the Heart at x=-18. Sync to a
    # new sample so software rendering speed cannot set the distance.
    last=room_frame(log)
    start=wait_for(lambda: (f:=room_frame(log))>last and f,"new room frame",15)
    press("d",hold=.03,during=lambda: wait_for(lambda: room_frame(log)>=start+30,"cross to P2",15))


def verify_switch(log,room,solo,carry,bond,hearts):
    visit,portal,_=log.partition("sanctuary: portal visit 1, next fight 2")
    votes=list(re.finditer(r"^sanctuary: votes (\d \d) frame (\d+)",visit,re.M))
    expected=(["1 1","0 0","2 2"] if solo else
              ["1 0","1 1","0 1","0 0","2 0","2 2"])
    if not portal or [m[1] for m in votes]!=expected:
        raise ValueError("Expected P1 heal, undo, P2 heal and portal in order")
    final=healed(carry,1,bond)
    before=[shown(visit[:m.start()]) for m in votes]
    target=[carry,healed(carry,0,bond),carry]
    if not solo:
        target=[carry,carry,target[1],carry,carry,carry]
    if before!=target or shown(visit)!=final:
        raise ValueError(f"Incorrect Sanctuary HUD before votes or portal: {before}, {shown(visit)}")
    # P1 starts under the tree, undoes and walks to the right-hand Heart.
    # P2 must be able to accept that heal without following P1 to the right.
    for i,vote in enumerate(votes):
        port=0 if solo else i%2
        spot=-18 if vote[1].startswith("2") and port==0 else -66
        frame=int(vote[2])
        # Catch a delayed jab or special even if the pickup frame was idle.
        for f in range(frame,frame+8):
            player=room.get((f,port))
            if player is None or abs(player.x-spot)>20 or player.action!=14:
                raise ValueError(f"Expected P{port+1} idle by the Heart at frame {f}, got {player}")
    receipts=re.findall(r"^coop: next A (\d+) B (\d+) hearts (\d+)",log,re.M)
    if [tuple(map(int,r)) for r in receipts]!=[(*final,hearts-1)]:
        raise ValueError("Wrong heal or Heart count at the portal")
