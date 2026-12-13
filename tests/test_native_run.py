import unittest

from native_run import transition


class PairedRun(unittest.TestCase):
    def test_trained_full_rehearsal_reaches_the_easy_boss(self):
        from native.check import rehearsal_settings
        from native.invite import classic_settings
        for ai,flags in (("progressive",{}),("pro",{"COOP_TEST_PRO":"1"}),
                         ("adaptive",{"COOP_TEST_ADAPTIVE":"1","COOP_TEST_PRO":"1"})):
            with self.subTest(ai=ai):
                actual=rehearsal_settings({"COOP_TEST_NATIVE_RUN":"1",**flags})
                expected=f"7-easy-33811-curated-{ai}-off-themed-classic-boss"
                self.assertEqual(actual,expected)
                self.assertEqual(classic_settings(actual).split("-")[:6],
                                 ["7","easy","33811","curated",ai,"off"])

    def test_short_checks_and_branches_keep_their_own_route(self):
        from native.check import rehearsal_settings, journey_settings
        self.assertEqual(rehearsal_settings({}),"13-hard-33811")
        self.assertEqual(rehearsal_settings({"COOP_TEST_ADAPTIVE":"1"}),
                         "13-hard-33811-curated-adaptive-off")
        self.assertEqual(rehearsal_settings({"COOP_TEST_PRO":"1"}),
                         "13-hard-33811-curated-pro-off")
        for seed in ("112","1055","544"):
            self.assertEqual(rehearsal_settings({"COOP_TEST_PLUS":seed,"COOP_TEST_ADAPTIVE":"1"}),
                             f"13-hard-{seed}-curated-adaptive+-off")
        for mode in ("adventure","roguelike"):
            self.assertEqual(rehearsal_settings({"COOP_TEST_NATIVE_RUN":"1","COOP_TEST_JOURNEY":mode,
                                                 "STAGES":"home"}),journey_settings(mode,"home"))

    def test_short_model_seeds_are_not_a_full_route(self):
        from native.check import rehearsal_settings
        for conflict in ({"COOP_TEST_PLUS":"112"},{"COOP_TEST_JOURNEY":"adventure"}):
            with self.assertRaises(ValueError):
                rehearsal_settings({"COOP_TEST_NATIVE_RUN":"1","COOP_TEST_ADAPTIVE":"1",**conflict})

    def test_boss_run_has_two_trained_rivals_then_one_after_six_visits(self):
        from native_run import trained_rivals
        pair={2:(0,2,"fox"),3:(1,20,"falco")}
        for style,opening,boss in (("pro",18,18),("adaptive",22,20)):
            self.assertEqual(trained_rivals(1,style),(pair,opening))
            for fight in range(2,7):
                self.assertEqual(trained_rivals(fight,style),({},None))
            self.assertEqual(trained_rivals(7,style),({2:(0,9,"marth")},boss))
        for fight in range(1,8):
            self.assertEqual(trained_rivals(fight,"progressive"),({},None))
        for fight,style in ((0,"adaptive"),(8,"pro"),(1,"adaptive+")):
            with self.assertRaises(ValueError):
                trained_rivals(fight,style)

    def test_trained_marth_uses_p3_but_finale_stocks_follow_the_seeded_pair(self):
        from native_run import paired_fixture, ROUTE
        self.assertEqual(ROUTE[-1],(32,12,9,6))
        self.assertEqual(paired_fixture("progressive").route,ROUTE)
        for style in ("pro","adaptive"):
            fixture=paired_fixture(style)
            self.assertEqual(fixture.route[:-1],ROUTE[:-1])
            self.assertEqual(fixture.route[-1],(32,9,12,6))
            self.assertEqual(fixture.stocks(7,9,12),(1,1,2,2))

    def test_one_lost_marth_stock_is_charged_to_the_second_rival_in_the_report(self):
        from pathlib import Path
        from struct import pack
        from tempfile import TemporaryDirectory
        from native_run import verify_boss_stocks

        # Game Start with P3 Marth, P4 Peach, then two frames of stock counts.
        start=bytearray(0x65+4*0x24)
        start[0],start[0x14]=0x36,32
        for port,fighter in enumerate((2,20,9,12)):
            start[0x65+port*0x24]=fighter
        raw=bytearray(b"\x35\x07\x36"+pack(">H",len(start)-1)+b"\x38\x00\x21")+start
        for frame,stocks in enumerate(((1,1,2,2),(0,0,1,2))):
            for port,count in enumerate(stocks):
                raw+=pack(">BiB27xB",0x38,frame,port,count)
        log=("classic: seed 33811 game 24 fight 7/7 stage 32 pair 9 12 level 6 hearts 0\n"
             "finale: scene 24 try 1 left 2 1 taken 1/4 best 1\n")
        with TemporaryDirectory() as tmp:
            root=Path(tmp)
            for side in ("0","1"):
                folder=root/side
                folder.mkdir()
                (folder/"output").write_text(log)
                (folder/"Encounter-024.slp").write_bytes(b"raw[$U#l"+pack(">I",len(raw))+raw)
            verify_boss_stocks(root)
            (root/"1/output").write_text(log.replace("left 2 1","left 1 2"))
            with self.assertRaisesRegex(ValueError,"finale results on seat 1"):
                verify_boss_stocks(root)

    def test_opener_retry_uses_fight_not_scene_for_the_practice_handicap(self):
        from pathlib import Path
        from tempfile import TemporaryDirectory
        from full_classic import audit_battle
        from native_run import paired_fixture
        fixture=paired_fixture("adaptive")
        # Minimal synthetic Game Start for a first-fight retry, then fight two.
        with TemporaryDirectory() as tmp:
            root=Path(tmp)
            for scene,fight,damage in ((2,1,(0,0)),(4,2,(64,23))):
                stage,a,b,level=fixture.route[fight-1]
                start=bytearray(0x65+4*0x24)
                start[0],start[0x14],start[16]=0x36,stage,255
                start[0x25:0x2d]=bytes.fromhex("fffffff80000000f")
                for port,fighter in enumerate((2,20,a,b)):
                    pos=0x65+port*0x24
                    start[pos],start[pos+15]=fighter,level
                for side in ("0","1"):
                    folder=root/side
                    folder.mkdir(exist_ok=True)
                    (folder/f"Encounter-{scene:03}.slp").write_bytes(b"raw[$U#l"+bytes(4)+b"\x35\x01"+start)
                    (folder/"output").write_text("20XX CPUs on\n"*scene+
                        "lineup: Themed goals Classic finale Boss Duo\n"+
                        f"classic: seed 33811 game {scene} fight {fight}/7 stage {stage} pair {a} {b} level {level}\n")
                observed=audit_battle(root,scene,fight,damage,lambda r,s,d,stocks:d,fixture)
                self.assertEqual(observed,(0,0,300,300) if scene==2 else (64,23,0,0))

    def test_no_extra_or_missing_pilots_even_on_a_rematch(self):
        from native_run import verify_pilots
        expected=[1,14,15]
        lines=["pilots: game 1 P3 3 P4 0 reaction 22f",
               "pilots: game 14 P3 1 P4 -1 reaction 20f",
               "pilots: game 15 P3 1 P4 -1 reaction 20f"]
        verify_pilots("\n".join(lines),expected)
        verify_pilots("coop: next A 0 B 5 hearts 2",[])
        for invalid in (lines[:2],lines+lines[-1:],lines+["pilots: game 2 P3 3 P4 0 reaction 22f"],
                        lines+["partner: game 1 P2 fighter 20 reaction 18f"]):
            with self.assertRaises(ValueError):
                verify_pilots("\n".join(invalid),expected)

    def test_milestone_recordings_require_both_exact_sequences(self):
        from native_run import recording_names
        names=[f"Encounter-{i:03}.slp" for i in range(1,6)]
        self.assertEqual(recording_names(names,names,milestone=True),names)
        for guest in (names[1:],names+["Encounter-006.slp"],names[:2]+names[3:]):
            with self.assertRaises(ValueError):
                recording_names(names,guest,milestone=True)
        shifted=names[1:]+["Encounter-006.slp"]
        with self.assertRaises(ValueError):
            recording_names(shifted,shifted,milestone=True)
        with self.assertRaises(ValueError):
            recording_names(names,names,milestone=False)

    def test_finale_retry_uses_its_own_bound(self):
        from native_run import retry_allowed
        self.assertTrue(retry_allowed(5,2,0,False))
        self.assertFalse(retry_allowed(5,3,0,True))
        self.assertFalse(retry_allowed(7,0,1,False))
        self.assertTrue(retry_allowed(7,3,1,True))
        self.assertFalse(retry_allowed(7,0,2,True))

    def test_a_loss_in_each_earlier_fight_cannot_stop_the_trained_rehearsal(self):
        from native_run import retry_allowed
        # Three shared continues spread across the first three fights.
        self.assertFalse(retry_allowed(4,3,0,True))
        self.assertTrue(retry_allowed(4,3,0,True,consecutive=0))
        self.assertTrue(retry_allowed(5,18,0,True,consecutive=15))
        self.assertFalse(retry_allowed(5,19,0,True,consecutive=16))
        self.assertTrue(retry_allowed(6,19,0,True,consecutive=0))
        self.assertTrue(retry_allowed(7,19,1,True,consecutive=0))
        self.assertFalse(retry_allowed(7,20,2,True,consecutive=1))
        self.assertFalse(retry_allowed(7,19,1,False,consecutive=0))

    def test_slow_fight_needs_progress_on_both_machines_and_a_final_score(self):
        from native_run import wait_for_score

        def run(guest,finish):
            elapsed=0
            def snapshots():
                def log(frame):
                    return ("replay: recording online game 16\n"
                            f"slippi: online frame {elapsed*30} wall 0 s\nscore: game 16 cpu outs 11\n"
                            "replay: recording online game 17\n"
                            f"slippi: online frame {frame} wall 1 s\n"
                            + ("score: game 17 cpu outs 12\n" if elapsed>=finish else ""))
                return [log(elapsed*18),log(guest(elapsed))]
            def both(done,label,seconds=360):
                nonlocal elapsed
                elapsed+=seconds
                if not all(done(log) for log in snapshots()):
                    raise TimeoutError(label)
            try:
                wait_for_score(both,snapshots,17)
            except TimeoutError:
                return False,elapsed
            return True,elapsed

        # A slow Wine client still reaches the score after six wall minutes.
        self.assertTrue(run(lambda t:t*17,420)[0])
        # Earlier games, just one moving client and a missing score cannot pass.
        self.assertEqual(run(lambda t:0,420),(False,180))
        self.assertEqual(run(lambda t:300,420),(False,360))
        self.assertEqual(run(lambda t:t*17,3600),(False,1800))

    def test_count_only_real_shared_finale_retries(self):
        from native_run import check_final_retry
        check_final_retry([(5,5),(6,7),(7,9)],9)
        for invalid in ([(6,7)],[(7,8)],[(7,8),(7,9)]):
            with self.assertRaises(ValueError):
                check_final_retry(invalid,9)

    def test_one_seat_cannot_advance_while_guest_reviews(self):
        from native_run import check_waiting
        log="play: continue fight 5 after game 5\nplay: continue fight 6 after game 7\n"
        check_waiting([log,log],2)
        leaked=log+"play: continue fight 7 after game 9\n"
        for pair in ([leaked,log],[log,leaked],[leaked,leaked]):
            with self.assertRaises(ValueError):
                check_waiting(pair,2)

    def test_guest_recap_cannot_start_a_new_seed(self):
        from native_run import check_waiting
        for seat in (0,1):
            logs=["",""]
            logs[seat]="play: retry after game 8\n"
            with self.assertRaisesRegex(ValueError,"recap"):
                check_waiting(logs,0)

    def test_hearts_are_earned_before_the_shared_choice(self):
        self.assertEqual(transition(1,(0,0),(13,4),2), (True,True,3,(13,4)))
        self.assertEqual(transition(1,(0,0),(None,17),2), (True,False,2,(100,17)))
        self.assertEqual(transition(2,(13,4),(37,8),3), (True,False,2,(0,8)))
        self.assertEqual(transition(5,(41,7),(None,32),0), (True,True,0,(0,32)))
        self.assertEqual(transition(5,(41,7),(68,33),0), (True,False,0,(68,33)))
        self.assertEqual(transition(5,(41,7),(68,None),1), (True,False,0,(0,100)))

    def test_no_portal_on_retry_or_finale(self):
        self.assertEqual(transition(5,(18,20),(None,None),2), (False,False,2,(0,0)))
        self.assertEqual(transition(7,(19,0),(40,None),2), (True,False,2,(40,100)))
