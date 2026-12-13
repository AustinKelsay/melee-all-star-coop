import unittest

from native_run import transition


class PairedRun(unittest.TestCase):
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
