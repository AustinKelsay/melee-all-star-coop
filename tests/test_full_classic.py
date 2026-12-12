import unittest

from full_classic import verify_roster


class StandardRoster(unittest.TestCase):
    def test_only_a_ko_can_leave_a_stale_stock_sample(self):
        from unittest.mock import patch
        from pathlib import Path
        from full_classic import confirmed_history
        def compare(a,b):
            with patch("full_classic.session_log",side_effect=[a,b]):
                return confirmed_history(Path("."))
        ko="coop: game 9 port 0 stocks 0 sync 0 percent 0"
        late=ko.replace("sync 0","sync 1")
        self.assertEqual(compare(ko,late),ko)
        live=late.replace("stocks 0","stocks 1")
        for a,b in ((ko,live),(ko,late.replace("percent 0","percent 1")),
                    (live,live.replace("sync 1","sync 0")),
                    (ko,late.replace("sync 1","sync 7")),
                    (ko,late.replace("port 0","port 1"))):
            with self.assertRaises(ValueError):
                compare(a,b)

    def test_boss_replay_is_distinct_from_short_encore(self):
        from full_classic import fixture_for, SHORT
        prefix="classic: seed 33811 game 1 fight 1/7 stage 28\nlineup: Themed goals Teamwork finale "
        boss=fixture_for(prefix+"Boss Duo\n")
        self.assertEqual(boss.stocks(6,9,12),(1,1,1,1))
        self.assertEqual(boss.stocks(7,9,12),(1,1,2,2))
        self.assertEqual(fixture_for(prefix+"Encore\n"),SHORT)
        self.assertEqual(SHORT.stocks(7,9,12),(1,1,1,2))
        with self.assertRaises(ValueError):
            fixture_for(prefix+"Bogus\n")

    def test_doubles_requires_real_last_hits(self):
        from arena_replay import State
        from full_classic import doubles_result
        start=State(1,0,0,0,0,300,1)
        battle={(-123,i):start for i in (2,3)}
        battle[12,2]=start._replace(damage=310,stocks=0)
        battle[612,3]=start._replace(damage=310,stocks=0)
        last={(12,2):1,(612,3):2}
        self.assertEqual(doubles_result("One-Two",battle,last),(True,"10s / 10s"))
        self.assertEqual(doubles_result("Tag Team",battle,last),(False,"P1 no hit"))
        self.assertEqual(doubles_result("Full Credit",battle,last),(False,"1 / 2 KOs"))
        last[612,3]=0
        self.assertEqual(doubles_result("Split KOs",battle,last),(True,"P1 1  /  P2 1"))
        self.assertEqual(doubles_result("Tag Team",battle,last),(True,"Both hit"))

    def test_first_goal_requires_an_exact_bonus_and_measurement(self):
        from arena_replay import State
        from full_classic import verify_first_goal
        start=State(1,0,0,0,0,300,1)
        battle={(-123,i):start for i in (2,3)}
        battle[12,2]=start._replace(damage=310,stocks=0)
        battle[612,3]=start._replace(damage=310,stocks=0)
        last={(12,2):1,(612,3):2}
        log=("goal: game 1 frames 745 progress 0/1 P1 0  /  P2 1\n"
             "challenge: game 1 Split KOs missed hearts 3 total 0\n")
        self.assertEqual(verify_first_goal(log,"Split KOs",battle,last),3)
        for bad in (log+log,log.replace("P1 0","P1 1"),log.replace("hearts 3","hearts 4")):
            with self.assertRaises(ValueError):
                verify_first_goal(bad,"Split KOs",battle,last)

    def test_all_26_opponents_once_with_four_distinct_duos(self):
        fights = [(n, 2*n-2, 2*n-1, f"Team {n}" if n%3==0 else None) for n in range(1,14)]
        # Reversed CPU seats on a continue represent the same fight.
        retry = fights[:3] + [(3,5,4,"Team 3")] + fights[3:]
        self.assertEqual(verify_roster(retry,13),26)
        for wrong in ([(3,4,6,"Team 3")], [(3,4,5,"Team 6")], [(3,4,5,None)],
                      [(3,4,25,"Team 3")], [(3,4,26,"Team 3")], []):
            with self.assertRaises(ValueError):
                verify_roster(fights[:2]+wrong+fights[3:],13)
        with self.assertRaises(ValueError):
            verify_roster(fights[:3]+[(3,4,5,"Other")]+fights[3:],13)
        with self.assertRaises(ValueError):
            verify_roster(fights[:3]+[(3,4,6,"Team 3")]+fights[3:],13)

    def test_early_ko_has_no_samples_during_the_partners_last_stock(self):
        from arena_replay import State
        from full_classic import final_players
        out = State(2,0,0.,0.,0.,113.,0)
        alive = State(20,0,0.,0.,0.,42.9,1)
        fight = {(300,0):out,(300,1):alive,(920,1):alive}
        self.assertEqual(final_players(fight), (None,42))
        with self.assertRaises(ValueError):
            final_players({(920,1):alive})
        with self.assertRaises(ValueError):
            final_players({(300,0):alive,(920,1):alive})

    def test_heart_eligibility_uses_survival_and_extra_damage(self):
        from full_classic import eligible
        self.assertTrue(eligible("Fast Friends", (0,0), (5,10), 3600))
        self.assertFalse(eligible("Fast Friends", (0,0), (5,10), 3601))
        self.assertTrue(eligible("Cover Me", (90,5), (100,80), 300))
        self.assertFalse(eligible("Cover Me", (90,5), (101,80), 300))
        self.assertTrue(eligible("Double Guard", (90,5), (130,45), 300))
        self.assertFalse(eligible("Double Guard", (90,5), (131,45), 300))
        for name in ("Fast Friends", "Cover Me", "Double Guard", "Stand Together"):
            self.assertFalse(eligible(name,(10,10),(None,10),60))

    def test_only_the_last_result_can_be_the_clear(self):
        from full_classic import verify_results
        wipe = "play: screen 5 ballot 7\n"
        win = "play: screen 4 ballot 0\n"
        verify_results(wipe+win, 1, True)
        verify_results(wipe*2, 2, False)
        for history in (win, win+wipe, wipe+win+wipe, wipe*2, wipe+win+win):
            with self.assertRaises(ValueError):
                verify_results(history, 1, True)

    def test_progressive_style_switches_on_the_correct_fight(self):
        from full_classic import verify_ai
        log = "20XX CPUs off, level 9\n"*12 + "20XX CPUs on, level 9\n"*13
        verify_ai(log, 11, 6, 13)
        verify_ai(log, 13, 7, 13)
        with self.assertRaises(ValueError):
            verify_ai(log.replace("CPUs on","CPUs off",1), 13, 7, 13)
        with self.assertRaises(ValueError):
            verify_ai(log, 27, 13, 13)

    def test_extended_draw_resets_only_after_the_26th_opponent(self):
        fights = [(n, (2*n-2)%26, (2*n-1)%26, f"Pair {n}" if n%3==0 else None)
                  for n in range(1,26)]
        self.assertEqual(verify_roster(fights,25),26)
        for bad in ((14,2,3,None), (15,2,3,"Pair 3")):
            wrong=list(fights)
            wrong[bad[0]-1]=bad
            with self.assertRaises(ValueError):
                verify_roster(wrong,25)
