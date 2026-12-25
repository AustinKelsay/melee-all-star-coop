import unittest
from launcher.home import quick_config
from launcher.modes import to_classic_spec


class QuickPlay(unittest.TestCase):
    def test_four_presets_with_seed_and_solo_scaling(self):
        for mode, campaign in [('allstar','classic'), ('adventure','adventure'),
                               ('roguelike','roguelike'), ('bossrush','bossrush')]:
            cfg = quick_config("solo", mode, 7, "easy", "wave")
            spec = to_classic_spec(dict(cfg, seed="33811"), play_kind="solo")
            self.assertEqual(spec.split("-")[9], campaign)
            self.assertTrue(spec.endswith("-outnumbered"))
            self.assertTrue(cfg["walk"])

    def test_simple_defaults_and_doubles(self):
        for kind, style in [('solo','duel'), ('solo','cpu'), ('couch','team')]:
            cfg = quick_config(kind, 'allstar', 13, 'normal', style)
            spec = to_classic_spec(dict(cfg, seed="33811"), play_kind=kind)
            self.assertEqual(spec.endswith("-1v1"), style == 'duel')
            self.assertEqual(cfg["partner_mode"] == 'cpu', style == 'cpu')
            self.assertEqual(cfg["roster"], 'grid' if style=='duel' else 'doubles')
        with self.assertRaises(ValueError):
            quick_config("couch", "allstar", 13, "normal", "duel")
