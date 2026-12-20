import unittest

from full_classic import verify_roster


class TrainedRun(unittest.TestCase):
    def test_native_rematch_checks_the_rivals_in_each_combat_room(self):
        from pro_replay import native_rivals
        sheik_luigi = {2: (0, 19, "sheik"), 3: (1, 7, "luigi")}
        # The same pair enters after regular CPUs or leaves a mixed team behind.
        self.assertEqual(native_rivals(544), ({}, sheik_luigi))
        self.assertEqual(native_rivals(1055), (sheik_luigi, {2: (0, 17, "yoshi")}))
        self.assertEqual(native_rivals(0), ({2: (0, 2, "fox"), 3: (1, 20, "falco")}, {}))
        with self.assertRaises(ValueError):
            native_rivals(33811)

    def test_seeded_adventure_choice_changes_healing_and_model_ownership(self):
        from pro_replay import trained_path
        partner = {1: (1, 20, "falco")}
        self.assertEqual(trained_path("spring", (8, 100)),
                         (0, (31, 17, 11, 1), (0, 80), {**partner, 2: (0, 17, "yoshi")}))
        self.assertEqual(trained_path("trial", (8, 100)),
                         (1, (8, 7, 19, 2), (8, 100),
                          {**partner, 2: (0, 7, "luigi"), 3: (1, 19, "sheik")}))
        with self.assertRaises(ValueError):
            trained_path("other", (8, 100))

    def test_all_trained_styles_keep_20xx_for_unmodeled_rivals(self):
        from full_classic import verify_ai
        for style in ("pro", "adaptive", "pro+", "adaptive+"):
            with self.subTest(style=style):
                verify_ai("20XX CPUs on", 1, 1, 7, style)
                with self.assertRaises(ValueError):
                    verify_ai("20XX CPUs on\n20XX CPUs off", 2, 2, 7, style)

    def test_full_run_uses_the_public_unassisted_solo_launch(self):
        from full_classic import RUNS, eligible, expected_goals, verify_team
        from journey_window import run_command
        fixture=RUNS["pro-solo"]
        self.assertEqual(run_command("pro-solo", None),
                         "make -s solo SELECT=grid ROUTE=first AI=adaptive PARTNER=pro")
        self.assertEqual(fixture.opening((11,14)),(11,14,0,0))
        self.assertEqual(expected_goals(fixture),{1:"Stand Together",5:"Guard P2"})
        self.assertTrue(eligible("Guard P2",(20,24),(None,49),450))
        self.assertFalse(eligible("Guard P2",(20,24),(12,50),450))
        self.assertFalse(eligible("Guard P2",(20,24),(12,None),450))
        p1=(2,0,0,1)
        verify_team((p1,(20,0,0,1)),True,pro_partner=True)
        verify_team((p1,(20,0,0,7)),True,rest=True,pro_partner=True)
        with self.assertRaises(ValueError):
            verify_team((p1,(20,1,0,7)),True,pro_partner=True)
        fights=[(i,a,b,None) for i,(_,a,b,_) in enumerate(fixture.route,1)]
        self.assertEqual(verify_roster(fights,7,themed=False),14)
        with self.assertRaises(ValueError):
            verify_roster(fights[:3]+[(4,2,3,None)]+fights[4:],7,themed=False)


class RoomMusic(unittest.TestCase):
    def test_shop_refusal_needs_one_cancel_sound(self):
        from array import array
        from math import sin, tau
        from journey_window import verify_shop_sound

        def tone(hz):
            samples=array("f")
            for i in range(2640):
                v=sin(tau*hz*i/48000)
                samples.extend((v,v))
            return bytes(samples)

        quiet=bytes(4096)
        cancel=tone(590)
        verify_shop_sound(quiet+cancel+quiet)
        for bad in (quiet, cancel+quiet+cancel, tone(990), cancel[:8000]):
            with self.assertRaises(ValueError):
                verify_shop_sound(bad)

    def test_only_count_silence_after_the_portal_approach(self):
        from full_classic import verify_portal_mix
        from io import BytesIO
        block=bytes(38400)
        active=b"\x01"+block[1:]
        recording=BytesIO(block*10+active+block*4+active)
        verify_portal_mix(recording,len(block)*10)
        with self.assertRaises(ValueError):
            verify_portal_mix(recording,0)


    def test_title_through_portal(self):
        from full_classic import verify_room_music
        fanfare = "jukebox: song 32000 Hz, 109312 frames, no loop\n"
        theme = "jukebox: song 32000 Hz, 878192 frames, loops\n"
        stage = "jukebox: song 32000 Hz, 3801840 frames, loops\n"
        start = "scene: major 08 minor 00\nsanctuary: visit 1 before fight 2\n"
        reveal = "scene: major 08 minor 02\n"
        portal = "sanctuary: portal visit 1, next fight 2\n"
        good = start+theme+reveal+portal+fanfare+stage
        verify_room_music(good,1)
        for description, broken in (
            ("hidden VS", good.replace(theme,fanfare+theme)),
            ("late theme", good.replace(theme+reveal,reveal+theme)),
            ("restart", good.replace(reveal,reveal+theme)),
            ("menu flash", good.replace(portal,portal+stage)),
            ("missing VS", good.replace(fanfare,"")),
            ("missing stage", good.removesuffix(stage)),
        ):
            with self.subTest(description), self.assertRaises(ValueError):
                verify_room_music(broken,1)


class SoloCampaign(unittest.TestCase):
    def test_captain_practice_checks_the_featured_and_hard_launches(self):
        from full_classic import captain_practice
        first=captain_practice("first")
        self.assertEqual(first.launch,"solo ROUTE=first LINEUP=captains FIGHT=3")
        self.assertEqual((first.seed,first.level,first.native,first.goal),(33811,2,False,None))
        self.assertEqual(first.stocks(4,15),(2,1))
        self.assertEqual(first.stocks(15,4),(1,2))
        hard=captain_practice("")
        self.assertEqual((hard.seed,hard.level,hard.native,hard.goal),(1,6,True,"Full Credit"))
        self.assertEqual(hard.stocks(6,21),(2,1))
        self.assertEqual(hard.stocks(21,6),(1,2))
        with self.assertRaises(ValueError):
            first.stocks(6,21)
        with self.assertRaises(ValueError):
            captain_practice("boss")


    def test_player_run_uses_public_solo_command(self):
        from unittest.mock import patch
        from journey_window import run_command
        with patch.dict("os.environ",clear=True):
            practice=run_command("boss-solo","roguelike")
            self.assertIn("PRACTICE=1",practice)
            self.assertIn("COOP_FULL_REHEARSAL=1",practice)
            with patch.dict("os.environ",COOP_TEST_LIVE_RUN="1"):
                self.assertEqual(run_command("boss-solo","roguelike"),
                                 "make -s solo PARTNER=cpu SELECT=grid MODE=roguelike ROUTE=boss")
                with patch.dict("os.environ",COOP_TEST_ELITE="1"):
                    self.assertEqual(run_command("boss-solo","adventure"),
                                     "make -s solo PARTNER=cpu SELECT=grid MODE=adventure ROUTE=boss FINALE=elite")

    def test_player_inputs_stop_at_the_result_and_leave_votes_alone(self):
        from journey_window import play_battle
        start="classic: seed 33811 game 3 fight 2/7"
        history="online frame 150 wall\nscore: game 1 done\n"+start+"\nonline frame 150 wall\n"
        def log():
            return history+("score: game 3 done" if len(keys)>=5 else "")
        def wait(ready,label,seconds):
            self.assertTrue(ready())
        def tap(*names,**kwargs):
            keys.append(names)
        keys=[]
        play_battle(start,3,log,wait,tap,lambda _:None,True)
        self.assertEqual(keys,[("a",),("3",),("1",),("3",),("4",)])
        keys.clear()
        play_battle(start,3,log,wait,tap,lambda _:None,True,from_left=True)
        self.assertEqual(keys,[("d",),("3",),("2",),("3",),("4",)])
        keys.clear()
        with self.assertRaises(ValueError):
            play_battle(start,3,lambda:history+"coop: interrupted",wait,tap,lambda _:None,True)
        self.assertEqual(keys,[])

    def test_solo_fights_do_not_repeat_the_same_side_attack_at_the_edge(self):
        from journey_window import play_battle
        for left in (True,False):
            keys=[]
            start="classic: seed 1092 game 1 fight 1/7"
            def log():
                return start+"\nonline frame 150 wall\n"+("score: game 1 done" if len(keys)>=17 else "")
            def tap(name,**_):
                keys.append(name)
            play_battle(start,1,log,lambda ready,*_:self.assertTrue(ready()),tap,lambda *_:None,
                        True,from_left=left)
            self.assertEqual(len(keys),17)
            self.assertEqual(keys[0],"d" if left else "a")
            self.assertEqual(set(keys[1:]),set("1234"))
            self.assertEqual(keys.count("1"),keys.count("2"))

    def test_two_live_players_attack_in_their_own_windows(self):
        from journey_window import play_battle
        start = "classic: seed 33811 game 1 fight 1/13"
        def log():
            return start+"\nonline frame 150 wall\n"+("score: game 1 done" if len(keys)>=5 else "")
        def tap(*names, title, hold):
            self.assertEqual(len(names),1)
            keys.append((title,names[0]))
        keys = []
        play_battle(start,1,log,lambda ready,*_:self.assertTrue(ready()),tap,lambda *args:None,
                    False,windows=("Linux","Windows"))
        # Each window's virtual keyboard controls its own local pad. The
        # result arrived between key presses, before the guest's next attack.
        self.assertEqual(keys,[("Linux","a"),("Windows","a"),("Linux","3"),
                               ("Windows","3"),("Linux","1")])

    def test_paired_attacks_require_independent_confirmed_pad_inputs(self):
        from journey_window import verify_paired_controls
        x = {(1,0):-1,(2,1):-1}
        y = {(2,0):-1,(2,1):-1,(4,0):-1,(4,1):0,(6,0):0,(6,1):-1}
        with self.assertRaisesRegex(ValueError,"P2"):
            verify_paired_controls(x,y,{7:5},from_left=False)
        verify_paired_controls(x,y,{7:6},from_left=False)
        with self.assertRaisesRegex(ValueError,"P1"):
            verify_paired_controls(x,{(2,0):-1,(2,1):-1},{7:7},from_left=False)
        with self.assertRaisesRegex(ValueError,"finalization"):
            verify_paired_controls(x,y,{},from_left=False)

    def test_confirmed_inputs_include_both_movement_and_attacks(self):
        from journey_window import verify_battle_controls
        move={(151,0):-1,(151,1):-1}
        attack={(187,0):-1}
        verify_battle_controls(move,attack,True)
        verify_battle_controls({(151,0):1},attack,True,from_left=True)
        with self.assertRaisesRegex(ValueError,"P1"):
            verify_battle_controls(move,attack,True,from_left=True)
        with self.assertRaisesRegex(ValueError,"P2"):
            verify_battle_controls(move,attack,False)
        with self.assertRaisesRegex(ValueError,"P1"):
            verify_battle_controls(move,{(187,1):-1},True)
        with self.assertRaisesRegex(ValueError,"P1"):
            verify_battle_controls({(151,1):-1},attack,True)
        verify_battle_controls(move,{**attack,(187,1):-1},False)

    def test_both_players_see_the_same_branch_and_wallet(self):
        from pathlib import Path
        from unittest.mock import patch
        from full_classic import confirmed_history
        a=("journey: step 1 ballot 1 split pick 0 fight 2 stage 8\n"
           "journey: step 1 ballot 2 agreed pick 1 fight 2 stage 3\n"
           "journey: balance ballot 2 coins 3 earned 3 upgrades 0 seed wins 0\n")
        b=a.replace("split pick 0","split pick 1")
        with patch("full_classic.session_log",side_effect=[a,b]):
            self.assertEqual(confirmed_history(Path(".")),a)
        for bad in (a,b.replace("coins 3","coins 4"),b.replace("agreed pick 1","agreed pick 0"),
                    b.replace("stage 8","stage 3"),b+b):
            with patch("full_classic.session_log",side_effect=[a,bad]), self.assertRaises(ValueError):
                confirmed_history(Path("."))

    def test_only_confirmed_wins_before_a_room_pay_once(self):
        from journey_window import verify_income
        first="journey: win 1 income 3 coins 3\n"
        retry="journey: win 4 income 1 coins 4\n"
        verify_income(first+retry,"roguelike",[2,5])
        paid="journey: win 1 prize 0 recovery 0 damage 0 0 hearts 2\n"
        verify_income(paid,"adventure",[2])
        with self.assertRaises(ValueError):
            verify_income(paid+paid,"adventure",[2])
        with self.assertRaises(ValueError):
            verify_income("","adventure",[2,5])
        for log in (first+first+retry,first,first+retry.replace("win 4","win 3"),retry+first):
            with self.assertRaises(ValueError):
                verify_income(log,"roguelike",[2,5])
        with self.assertRaises(ValueError):
            verify_income(first,"adventure",[2])

    def test_bounty_and_forge_openings(self):
        from journey_window import rogue_win, UPGRADES
        def win(fight,captain,goal,wallet,items,result):
            owned=sum(UPGRADES[item] for item in items)
            return rogue_win(fight,captain,goal,wallet,owned,result)
        self.assertEqual(win(4,True,True,1,["charm","tea"],(60,9)),(5,2,20,0,(30,0)))
        self.assertEqual(win(4,True,False,1,["charm","purse"],(None,21)),(4,2,20,0,(100,1)))
        self.assertEqual(win(6,False,False,0,["charm"],(20,4)),(1,0,5,0,(15,0)))
        self.assertEqual(win(3,False,False,0,["bell","wind","tea"],(46,None)),(1,0,0,25,(11,35)))
        self.assertEqual(win(4,True,False,3,["bell","spirit"],(90,60)),(3,2,0,0,(75,45)))

    def test_adventure_prizes_and_stocks(self):
        from journey_window import TRIALS, adventure_prize, selected_route, journey_fixture
        fixture=journey_fixture("boss-solo","adventure")
        risk=selected_route(fixture,{2:0,4:1,6:0},TRIALS,"adventure")
        safe=selected_route(fixture,{2:1,4:0,6:1},TRIALS,"adventure")
        self.assertEqual(risk.stocks(4,17,24),(1,1,2,1))
        self.assertEqual(risk.stocks(4,24,17),(1,1,1,2))
        self.assertEqual(safe.stocks(4,14,13),(1,1,1,1))
        self.assertEqual(safe.stocks(6,8,7),(1,1,2,1))
        for start in (0,8,16):
            for met,off in ((True,False),(False,True),(False,False)):
                self.assertEqual(adventure_prize(start+2,1,off,met),(int(met or off),0))
                self.assertEqual(adventure_prize(start+4,1,off,met),(1+int(met or off),0))
                self.assertEqual(adventure_prize(start+6,1,off,met),(2+int(met or off),0))
                self.assertEqual(adventure_prize(start+8,1,off,met),(0,int(met or off)))
                self.assertEqual(adventure_prize(start+4,0,off,False),(0,0))
        self.assertEqual(adventure_prize(5,None,False,True),(1,0))

    def test_a_slow_captain_does_not_consume_the_whole_paired_rehearsal(self):
        from journey_window import journey_fixture, retry_allowed
        rehearsal=journey_fixture("native","roguelike")
        # An actual Wine run used 13 retries on the Captain and one at
        # fight five. Its third loss at six must still allow a continue.
        self.assertTrue(retry_allowed(rehearsal,17,3))
        self.assertTrue(retry_allowed(rehearsal,30,16))
        self.assertFalse(retry_allowed(rehearsal,31,17))
        short=journey_fixture("boss-easy","roguelike")
        self.assertTrue(retry_allowed(short,5,1))
        self.assertFalse(retry_allowed(short,6,1))

    def test_paired_last_fork_can_take_shrine_or_shop_after_the_captain(self):
        from journey_window import TRIALS, journey_fixture, paired_roads, selected_route
        for mode,first in (("adventure",1),("roguelike",0)):
            fixture=journey_fixture("native",mode)
            for last in ("left","right"):
                roads=paired_roads(mode,last)
                self.assertEqual(roads,{2:first,4:1,6:int(last=="right")})
                trial=selected_route(fixture,roads,TRIALS,mode)
                self.assertEqual(trial.route[3],TRIALS[4])
                self.assertEqual(trial.route[5],(3,18,19,6) if last=="left" else TRIALS[6])
                self.assertEqual(trial.captains,(4,6) if mode=="adventure" and last=="right" else (4,))
                self.assertEqual(trial.stocks(7,9,12),(1,1,2,2))
        with self.assertRaises(ValueError):
            paired_roads("adventure","unknown")

    def test_paired_stage_choices_keep_the_captain_on_the_right(self):
        from journey_window import TRIALS, journey_fixture, paired_stages, selected_route
        from native.check import journey_settings
        fixture=journey_fixture("native","roguelike")
        for pool,stages in (("curated",(28,3,31,28,31,8,32)),
                            ("home",(28,31,28,8,31,8,32)),
                            ("competitive",(8,32,3,31,28,8,32))):
            with self.subTest(pool=pool):
                self.assertEqual(journey_settings("adventure",pool),
                                 f"7-easy-33811-{pool}-vanilla-curated-themed-teamwork-boss-adventure")
                base,branches=paired_stages(fixture,TRIALS,pool)
                right=selected_route(base,{2:1,4:1,6:1},branches,"roguelike")
                self.assertEqual(tuple(row[0] for row in right.route),stages)
                self.assertEqual(right.route[3][1:],(17,24,4))
                self.assertEqual(right.stocks(4,24,17),(1,1,1,2))
                self.assertEqual(right.captains,(4,))
                self.assertEqual(base.route[3][1:],fixture.route[3][1:])
        self.assertEqual(TRIALS[4],(28,17,24,4))
        with self.assertRaises(ValueError):
            paired_stages(fixture,TRIALS,"random")

    def test_the_first_forge_is_free_even_before_earning_a_goal(self):
        from journey_window import verify_first_forge
        log=("journey: step 1 ballot 1 agreed pick 1 fight 2 stage 8 CPUs 3 12 level 2 goal 1 damage 25 20 hearts 2\n"
             "journey: balance ballot 1 coins 3 earned 3 upgrades 0 seed wins 0\n"
             "journey: step 3 ballot 2 agreed pick 0 fight 2 stage 8 CPUs 3 12 level 2 goal 1 damage 25 20 hearts 2\n"
             "journey: balance ballot 2 coins 3 earned 3 upgrades 64 seed wins 0\n")
        verify_first_forge(log,(25,20))
        for old,new in (("coins 3","coins 0"),("upgrades 64","upgrades 128"),
                        ("step 3","step 2"),("damage 25","damage 20"),("hearts 2","hearts 3")):
            with self.subTest(old=old), self.assertRaises(ValueError):
                verify_first_forge(log.replace(old,new),(25,20))
        with self.assertRaises(ValueError):
            verify_first_forge(log+log,(25,20))

    def test_paired_practice_has_one_assisted_opener_and_checks_captain_retries(self):
        from journey_window import journey_fixture, selected_route, TRIALS
        for campaign in ("adventure","roguelike"):
            guest=journey_fixture("native",campaign)
            run=selected_route(guest,{2:0,4:1,6:1},TRIALS,campaign)
            self.assertEqual(run.opening((0,0),1),(0,0,300,300))
            self.assertEqual(run.opening((0,0),2),(0,0,0,0))
            self.assertEqual(run.opening((80,35),7),(80,35,0,0))
            self.assertEqual(run.stocks(4,24,17),(1,1,1,2))
            self.assertEqual(run.stocks(4,17,24),(1,1,2,1))
            self.assertEqual(run.stocks(7,12,9),(1,1,2,2))
        self.assertEqual(journey_fixture("boss-easy","adventure").opening((10,20),7),
                         (10,20,300,300))

    def test_only_the_rivals_change_starting_damage(self):
        from unittest.mock import patch
        from journey_window import journey_fixture
        with patch.dict("os.environ",clear=True):
            rehearsal=journey_fixture("boss-solo","roguelike")
            with patch.dict("os.environ",COOP_TEST_LIVE_RUN="1"):
                player=journey_fixture("boss-solo","roguelike")
            self.assertNotEqual(rehearsal,player)
            self.assertEqual(rehearsal.opening((71,100)),(71,100,300,300))
            self.assertEqual(player.opening((71,100)),(71,100,0,0))
            self.assertEqual(player.opening((0,0)),(0,0,0,0))
            self.assertEqual(player.route,rehearsal.route)
            self.assertEqual(player.stocks(7,9,12),(1,1,2,2))

    def test_ordinary_run_rejects_practice_and_conflicting_fixtures(self):
        from unittest.mock import patch
        from journey_window import run_command
        with patch.dict("os.environ",COOP_TEST_LIVE_RUN="1",clear=True):
            for name,game in (("native","adventure"),("boss-solo","classic"),
                              ("boss-easy","roguelike"),("boss-solo",None)):
                with self.subTest(name=name,game=game), self.assertRaises(ValueError):
                    run_command(name,game)
            for flag in ("PRACTICE","COOP_PRACTICE","COOP_FULL_REHEARSAL","COOP_SOLO_REHEARSAL",
                         "COOP_TEST_POOR","COOP_TEST_DESKTOP","COOP_TEST_SELECT","COOP_TEST_SWEEP","FIGHT"):
                with self.subTest(flag=flag), patch.dict("os.environ",{flag:"1"}), self.assertRaises(ValueError):
                    run_command("boss-solo","adventure")


class StopRehearsal(unittest.TestCase):
    def test_last_shop_route_and_restart(self):
        from unittest.mock import patch
        from full_classic import verify_fresh_start
        from journey_window import journey_fixture
        with patch.dict("os.environ",COOP_TEST_LAST_SHOP="1"):
            r=journey_fixture("boss-easy","roguelike")
            self.assertEqual((r.seed,r.goals,r.finale),(3,"Off","Elite"))
            self.assertEqual(r.route[5],(28,2,20,6))
            self.assertEqual(journey_fixture("boss-easy","adventure").seed,33811)
        history=("play: retry after game 7\n"
                 "classic: seed 4 game 14 fight 1/7 stage 8 pair 17 5 level 1 hearts 2\n")
        verify_fresh_start(history,13,seed=4)
        for wrong in (history.replace("seed 4","seed 33812"),history.replace("pair 17 5","pair 4 2")):
            with self.assertRaises(ValueError):
                verify_fresh_start(wrong,13,seed=4)


    def test_shop_with_only_save_cannot_split(self):
        from journey_window import split_stop
        self.assertFalse(split_stop(False, 3, False, 2))
        self.assertTrue(split_stop(False, 3, False, 3))
        self.assertTrue(split_stop(False, 1, True, 0))
        self.assertFalse(split_stop(True, 1, False, 7))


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
        prefix="classic: seed 33811 game 1 fight 1/7 stage 28 pair 2 20 level 5 hearts 2\nlineup: Themed goals Teamwork finale "
        boss=fixture_for(prefix+"Boss Duo\n")
        self.assertEqual(boss.stocks(6,9,12),(1,1,1,1))
        self.assertEqual(boss.stocks(7,9,12),(1,1,2,2))
        self.assertEqual(fixture_for(prefix+"Encore\n"),SHORT)
        self.assertEqual(SHORT.stocks(7,9,12),(1,1,1,2))
        with self.assertRaises(ValueError):
            fixture_for(prefix+"Bogus\n")

    def test_easy_boss_clear_is_distinct_from_hard_boss(self):
        from full_classic import fixture_for
        def opening(level):
            return (f"classic: seed 33811 game 1 fight 1/7 stage 28 pair 2 20 level {level} hearts 2\n"
                    "lineup: Themed goals Teamwork finale Boss Duo\n")
        easy=fixture_for(opening(1))
        self.assertEqual(easy.difficulty,"easy")
        self.assertIsNone(easy.continues)
        self.assertEqual(easy.route[-1],(32,12,9,6))
        self.assertEqual(fixture_for(opening(5)).difficulty,"hard")
        with self.assertRaises(ValueError):
            fixture_for(opening(3))

    def test_milestone_save_and_heal_must_use_both_portals_in_order(self):
        from full_classic import verify_milestone_choices
        rows=["visit 1 before fight 2 hearts 3","portal visit 1, next fight 2",
              "visit 2 before fight 3 hearts 3","votes 1 0 frame 76","votes 1 1 frame 102",
              "portal visit 2, next fight 3"]
        def log(lines):
            return "".join("sanctuary: "+row+"\n" for row in lines)
        verify_milestone_choices(log(rows))
        for mutated in (rows[:1]+rows[2:],rows+[rows[-1]],rows[:3]+rows[3:5][::-1]+rows[5:],
                        rows[:1]+["votes 1 0 frame 10"]+rows[1:]):
            with self.assertRaises(ValueError):
                verify_milestone_choices(log(mutated))

    def test_guest_crossing_and_jump_precede_the_leader_exit(self):
        from full_classic import verify_guest_crossing
        from arena_replay import State
        def movement(jump=22,guest=45,leader=21,wait=45):
            def at(x,y=0):
                return State(1,14,x,y,1,0,1)
            return {(f,p):at(-69 if f<wait else leader) if p==0 else
                    at(-63,jump) if f==1 else at(guest)
                    for f in range(1,wait+1) for p in (0,1)}
        verify_guest_crossing(movement())
        for bad in (movement(jump=2),movement(guest=1),movement(wait=4),
                    movement(leader=-69)):
            with self.assertRaises(ValueError):
                verify_guest_crossing(bad)

    def test_solo_clear_cannot_pass_for_two_humans(self):
        from full_classic import fixture_for, verify_team
        lobby="classic: seed 33811 game 1 fight 1/7 stage 28 pair 2 20 level 1 hearts 2\n"
        lobby+="lineup: Themed goals Teamwork finale Boss Duo\n"
        team=fixture_for(lobby)
        cpu_run=fixture_for("solo: P1 GC port 0, CPU level 7\n"+lobby)
        self.assertFalse(team.solo)
        self.assertTrue(cpu_run.solo)
        p1=(2,0,0,1)
        partner=(20,1,0,7)
        second=(20,0,0,1)
        verify_team((p1,partner),cpu_run.solo)
        verify_team((p1,second),team.solo)
        verify_team((p1,(20,0,0,7)),cpu_run.solo,rest=True)
        for players,fixture,rest in (((p1,partner),team,False),((p1,second),cpu_run,False),
                                     ((p1,partner),cpu_run,True),((p1,(20,1,0,8)),cpu_run,False),
                                     ((p1,(20,0,1,1)),team,False)):
            with self.assertRaises(ValueError):
                verify_team(players,fixture.solo,rest)

    def test_missing_or_partial_rival_reports_cannot_prove_a_clear(self):
        from pathlib import Path
        from tempfile import TemporaryDirectory
        from full_classic import check_finale_reports, RUNS
        with TemporaryDirectory() as folder:
            root=Path(folder)
            for seat in ("0","1"):
                (root/seat).mkdir()
                (root/seat/"output").write_text("")
            with self.assertRaises(ValueError):
                check_finale_reports(root,RUNS["boss-easy"],archived=True)
            with self.assertRaises(ValueError):
                check_finale_reports(root,RUNS["boss"])
            (root/"1/output").write_text("finale: scene 13 try 1 left 0 0 taken 4/4 best 4\n")
            with self.assertRaises(ValueError):
                check_finale_reports(root,RUNS["boss"],archived=True)

    def test_stopped_rehearsal_is_never_counted_as_a_clear(self):
        from full_classic import check_ending, RUNS
        easy=RUNS["boss-easy"]
        check_ending(easy,5,False,stopped=True)
        check_ending(easy,1,True)
        check_ending(RUNS["boss"],1,False)
        for args in ((easy,5,False,False),(easy,5,True,True),(easy,4,False,True),
                     (RUNS["boss"],1,False,True),(RUNS["boss"],2,True,False)):
            with self.assertRaises(ValueError):
                check_ending(*args)

    def test_new_run_after_boss_clear_has_a_fresh_seed_and_hearts(self):
        from full_classic import verify_fresh_start
        restart="play: retry after game 8\n"
        opening="classic: seed 33812 game 15 fight 1/7 stage 28 pair 4 2 level 1 hearts 2\n"
        verify_fresh_start(restart+opening,14)
        for bad in (opening, restart+opening.replace("33812","33811"),
                    restart+opening.replace("hearts 2","hearts 0"),
                    restart+opening.replace("game 15","game 14"),
                    restart+restart+opening):
            with self.assertRaises(ValueError):
                verify_fresh_start(bad,14)

    def test_long_rematch_checks_the_real_ballot_length_and_original_supply(self):
        from full_classic import verify_fresh_start
        for length,hearts in ((13,3),(25,5)):
            scenes=length*2+1  # two continues and one fewer room than fights
            restart=f"play: retry after game {length+2}\n"
            opening=f"classic: seed 33812 game {scenes+1} fight 1/{length} stage 28 pair 4 2 level 1 hearts {hearts}\n"
            verify_fresh_start(restart+opening,scenes,length)
            for bad in (opening.replace(f"hearts {hearts}","hearts 2"),opening.replace(f"1/{length}","1/7")):
                with self.assertRaises(ValueError):
                    verify_fresh_start(restart+bad,scenes,length)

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
        self.assertTrue(eligible("Stay Close", (60,11), (70,36), 300))
        self.assertFalse(eligible("Stay Close", (60,11), (70,37), 300))
        self.assertFalse(eligible("Stay Close", (60,11), (None,11), 300))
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

    def test_vanilla_rehearsal_keeps_standard_cpus_through_the_finale(self):
        from full_classic import verify_ai, RUNS
        ai=RUNS["boss-easy"].ai
        self.assertEqual(ai,"vanilla")
        verify_ai("20XX CPUs off\n"*13,13,7,7,ai)
        with self.assertRaises(ValueError):
            verify_ai("20XX CPUs off\n"*12+"20XX CPUs on\n",13,7,7,ai)

    def test_competitive_ai_is_active_on_the_first_fight(self):
        from full_classic import verify_ai
        verify_ai("20XX CPUs on\n",1,1,7,"competitive")
        with self.assertRaises(ValueError):
            verify_ai("20XX CPUs off\n",1,1,7,"competitive")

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
