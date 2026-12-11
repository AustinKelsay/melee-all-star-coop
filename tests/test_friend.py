import unittest
from arena_friend import signature, verify
from arena_replay import State

class FriendCheck(unittest.TestCase):
    def test_signature_covers_all_seats_and_is_order_independent(self):
        states = {(f, p): State(p, 3, 1., 0., 1., 0., 1) for p in range(4) for f in (-1,0)}
        states[0, 2] = states[0, 2]._replace(stocks=0)
        states[0, 3] = states[0, 3]._replace(stocks=0)
        original = signature(states)
        self.assertEqual(original, signature(dict(reversed(list(states.items())))))
        states[0, 1] = states[0, 1]._replace(damage=1.)
        self.assertNotEqual(original, signature(states))
        del states[0, 1]
        del states[-1, 1]
        with self.assertRaises(ValueError):
            signature(states)

    def test_wrong_build_does_not_pass(self):
        with self.assertRaises(ValueError):
            verify(__file__, "0"*64, "release")
