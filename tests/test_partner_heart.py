"""Check an ordinary player changing from P1's Heart to P2's Heart."""
import unittest

from arena_replay import State


def fighter(x,action=14):
    return State(22,action,x,0,1,0,1)


def standing(*positions):
    return {(frame+offset,port):fighter(x) for frame,port,x in positions for offset in range(8)}


class PartnerHeart(unittest.TestCase):
    def test_both_rivals_and_levels_match_the_selected_path(self):
        from journey_window import check_pairing
        trial=(3,3,18,2)
        check_pairing((3,18,3,2,2),trial)
        for wrong in ((8,3,18,2,2),(3,18,4,2,2),(3,3,18,1,2),(3,3,18,2,1)):
            with self.assertRaises(ValueError):
                check_pairing(wrong,trial)

    def test_capture_allows_room_to_draw_after_simulation_has_settled(self):
        from partner_heart import wait_for_display
        log="slippi: online frame 2400 wall 11\nsanctuary: movement ready\nslippi: online frame 180 wall 12\n"
        def wait(predicate,label,seconds):
            nonlocal log
            for frame in (180,210,240,270):
                log+=f"slippi: online frame {frame} wall 13\n"
                if predicate():
                    self.assertEqual(frame,270)
                    return
            self.fail(label)
        wait_for_display(lambda:log,wait)

    def test_walk_uses_one_interval_of_room_frames(self):
        from partner_heart import cross_room
        events=[]
        log="slippi: online frame 3450 wall 110\nsanctuary: movement ready\nslippi: online frame 150 wall 115\n"
        frames=iter((150,180,180,210))
        def wait(predicate,label,seconds):
            nonlocal log
            for frame in frames:
                log+=f"slippi: online frame {frame} wall 123\n"
                events.append(frame)
                if ready:=predicate():
                    return ready
            self.fail(label)
        def press(key,hold,during):
            events.append(key)
            during()
            events.append("release")
        cross_room(lambda:log,wait,press)
        self.assertEqual(events,[150,180,"d",180,210,"release"])

    def test_spend_one_heart_after_undo_with_shared_heart(self):
        from partner_heart import verify_switch
        log="""sanctuary: movement ready
sanctuary: HUD P1 63
sanctuary: HUD P2 86
sanctuary: votes 1 1 frame 30
sanctuary: HUD P1 0
sanctuary: HUD P2 51
sanctuary: votes 0 0 frame 90
sanctuary: HUD P1 63
sanctuary: HUD P2 86
sanctuary: votes 2 2 frame 165
sanctuary: HUD P2 0
sanctuary: HUD P1 28
sanctuary: portal visit 1, next fight 2
coop: next A 28 B 0 hearts 2
"""
        room=standing((30,0,-69),(90,0,-69),(165,0,-18))
        verify_switch(log,room,True,(63,86),True,3)
        for bad in (log.replace("2 2 frame","1 1 frame"),
                    log.replace("P2 51","P2 52"),
                    log.replace("P1 63\nsanctuary: HUD P2 86\nsanctuary: votes 2","P1 0\nsanctuary: HUD P2 86\nsanctuary: votes 2"),
                    log.replace("P1 28","P1 63"),log.replace("hearts 2","hearts 1"),
                    log+"coop: next A 28 B 0 hearts 2\n"):
            with self.assertRaises(ValueError):
                verify_switch(bad,room,True,(63,86),True,3)
        for frame,bad in ((165,fighter(-66)),(165,fighter(-18,44)),(167,fighter(-18,44)),(91,fighter(-69,341))):
            with self.assertRaises(ValueError):
                verify_switch(log,{**room,(frame,0):bad},True,(63,86),True,3)

    def test_couch_partner_agrees_from_the_other_heart(self):
        from partner_heart import verify_switch
        log="""sanctuary: movement ready
sanctuary: HUD P1 46
sanctuary: HUD P2 100
sanctuary: votes 1 0 frame 30
sanctuary: votes 1 1 frame 50
sanctuary: HUD P1 0
sanctuary: votes 0 1 frame 120
sanctuary: HUD P1 46
sanctuary: votes 0 0 frame 140
sanctuary: votes 2 0 frame 190
sanctuary: votes 2 2 frame 210
sanctuary: HUD P2 0
sanctuary: portal visit 1, next fight 2
coop: next A 46 B 0 hearts 1
"""
        room=standing((30,0,-69),(50,1,-63),(120,0,-69),(140,1,-63),(190,0,-18),(210,1,-63))
        verify_switch(log,room,False,(46,100),False,2)
        for bad in (log.replace("votes 2 0","votes 2 2"),log.replace("P1 46","P1 0"),
                    log.replace("P2 0","P2 100"),log.replace("next A 46","next A 0")):
            with self.assertRaises(ValueError):
                verify_switch(bad,room,False,(46,100),False,2)
        for frame,bad in ((210,fighter(-18)),(214,fighter(-63,44))):
            with self.assertRaises(ValueError):
                verify_switch(log,{**room,(frame,1):bad},False,(46,100),False,2)
