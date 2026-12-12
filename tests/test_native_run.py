import unittest

from native_run import transition


class PairedRun(unittest.TestCase):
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
