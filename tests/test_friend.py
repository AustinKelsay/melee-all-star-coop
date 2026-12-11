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

    def test_last_attack_changes_the_fight_code_even_when_the_score_matches(self):
        from arena_replay import compare
        recorded = {(f, p): State(p, 14, 0., 0., 1., 0., 1)
                    for f in range(-123, 212) for p in range(4)}
        corrected = recorded.copy()
        for f in range(207, 212):
            corrected[f, 1] = recorded[f, 1]._replace(action=63)
        self.assertNotEqual(signature(recorded), signature(corrected))
        with self.assertRaisesRegex(ValueError, "different player states"):
            compare(recorded, corrected, (0, 0, 0, 0))

    def test_wrong_build_does_not_pass(self):
        with self.assertRaises(ValueError):
            verify(__file__, "0"*64, "release")

    def test_windows_setup_checks_its_own_archive(self):
        from unittest.mock import patch, call
        from contextlib import redirect_stdout
        from io import StringIO
        from pathlib import Path
        import arena_friend
        output = StringIO()
        with patch("sys.argv", ["check", "setup", "melee.iso", "--windows", "guest.zip"]), \
             patch.object(arena_friend, "verify") as check, redirect_stdout(output):
            arena_friend.main()
        self.assertEqual(check.call_args_list, [
            call(Path("melee.iso"), arena_friend.DISC, "Disc image"),
            call(Path("guest.zip"), arena_friend.WINDOWS, "Windows archive")])
        self.assertNotEqual(arena_friend.WINDOWS, arena_friend.LINUX)
        self.assertIn("Windows archive matches", output.getvalue())
