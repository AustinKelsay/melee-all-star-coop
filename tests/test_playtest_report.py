"""Unit tests for the private, read-only playtest telemetry report."""
from contextlib import redirect_stdout
import io
import json
from pathlib import Path
import tempfile
import unittest

import playtest_report as pr


class PlaytestReportTest(unittest.TestCase):
    def make_session(self, root, name, log0, *, log1=None, input_txt="", career=None):
        folder = root / name
        (folder / "0").mkdir(parents=True)
        (folder / "0" / "output").write_text(log0)
        if input_txt:
            (folder / "0" / "input.txt").write_text(input_txt)
        if log1 is not None:
            (folder / "1").mkdir(parents=True)
            (folder / "1" / "output").write_text(log1)
        if career is not None:
            (folder / "career").write_text(career)
        return folder

    def test_classifies_human_scripted_and_assisted_origins(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            minimal = "classic: seed 42 game 1 fight 1/7 stage 28 pair 2 20 level 1 hearts 2\n"
            human = self.make_session(
                root,
                "play.hum111",
                "solo: P1 GC port 4, CPU level 7\n" + minimal,
                career="0123456789abcdef0123456789abcdef solo\n",
            )
            scripted = self.make_session(
                root,
                "play.scr222",
                "opengl: WARNING software rendering (llvmpipe): none\naudio: dummy (default)\n" + minimal,
            )
            assisted = self.make_session(
                root,
                "play.ast333",
                minimal,
                input_txt="@match\n0\n@loop 24\n0 cy=-127\n",
            )
            fixture = self.make_session(
                root,
                "run.fix444",
                minimal + "coop: synthetic first win\n",
            )

            self.assertEqual(pr.classify_session(human, (human / "0/output").read_text()), ("human", "solo"))
            self.assertEqual(pr.classify_session(scripted, (scripted / "0/output").read_text()), ("scripted", "unknown"))
            self.assertEqual(pr.classify_session(assisted, (assisted / "0/output").read_text()), ("assisted", "unknown"))
            self.assertEqual(pr.classify_session(fixture, (fixture / "0/output").read_text()), ("assisted", "unknown"))

    def test_trained_and_numbered_partners_keep_the_selected_settings(self):
        start = "classic: seed 33811 game 19 fight 6/7 stage 3 pair 17 10 level 5 hearts 0\n"
        for stage in ("Home mix", "Curated", "Competitive", "Classic Variety", "Classic Chaos"):
            for partner in ("Pro", "7"):
                with self.subTest(stage=stage, partner=partner):
                    settings = (f"play: settings 7 Easy {stage} Adaptive+ Off partner 19 "
                                f"level {partner} Captains Teamwork Boss Duo\n")
                    run, = pr.parse_runs(settings + start, origin="scripted", play_mode="solo")
                    self.assertEqual((run.difficulty, run.lineup, run.goals, run.finale),
                                     ("Easy", "Captains", "Teamwork", "Boss Duo"))

    def test_blitz_bonus_is_not_heart_healing(self):
        log = ("play: settings 7 Easy Classic Chaos Dynamic+ Scrambles Only partner 20 level Pro Captains Classic Boss Duo\n"
               "classic: seed 8 game 9 fight 5/7 stage 17 pair 4 7 level 7 hearts 2\n"
               "coop: game 9 port 0 stocks 1 sync 1 percent 72\n"
               "coop: game 9 port 1 stocks 1 sync 1 percent 40\n"
               "classic: carryover game 9 damage 12 0\n"
               "coop: next A 0 B 0 hearts 1\n")
        run, = pr.parse_runs(log, origin="scripted")
        self.assertEqual(run.difficulty, "Easy")
        self.assertEqual(run.total_heart_heal_pct, 12)

    def test_late_solo_fight_takes_difficulty_from_the_complete_record(self):
        # Fight six of Easy already has level 5 CPUs. A partial log can
        # otherwise look like the opener of Hard.
        start = "classic: seed 33811 game 19 fight 6/7 stage 3 pair 17 10 level 5 hearts 0\n"
        fields = "14 1 33811 6 7 1 0 0 0 0 0 0 4 0 0 0 0"
        for row, expected in (
            (f"v5 {fields} 1\n", "Easy"),
            (f"v4 {fields}\n", "Easy"),
            (f"v5 {fields} 1", "Hard"),  # Still being written.
            (f"v5 {fields}\n", "Hard"),
            (f"v5 {fields} 2\n", "Hard"),
        ):
            with self.subTest(record=row):
                run, = pr.parse_runs(start + "record: " + row, origin="scripted", play_mode="solo")
                self.assertEqual(run.difficulty, expected)

    def test_classic_hearts_zero_benefit_continues_and_new_run(self):
        log = "\n".join([
            "solo: P1 GC port 4, CPU level 7",
            "lineup: Shuffle goals Classic finale Elite",
            "classic: seed 33811 game 1 fight 1/7 stage 28 pair 2 20 level 3 hearts 2",
            "coop: game 1 port 0 stocks 1 sync 1 percent 0",
            "coop: game 1 port 1 stocks 1 sync 1 percent 65",
            "challenge: game 1 Stand Together earned hearts 3 total 1",
            "sanctuary: visit 1 before fight 2 hearts 3",
            # Spend a Heart on P1 at 0% (zero-benefit heal!) while P2 stays at 65%
            "coop: next A 0 B 65 hearts 2",
            "classic: seed 33811 game 3 fight 2/7 stage 8 pair 6 1 level 4 hearts 2",
            "coop: game 3 port 0 stocks 0 sync 0 percent 0",
            "coop: game 3 port 1 stocks 0 sync 0 percent 0",
            "coop: defeat",
            # Continue keeps the same Run alive!
            "play: continue fight 2 after game 3",
            "classic: seed 33811 game 4 fight 2/7 stage 8 pair 6 1 level 4 hearts 2",
            "coop: game 4 port 0 stocks 1 sync 1 percent 88",
            "coop: game 4 port 1 stocks 0 sync 0 percent 0",
            "sanctuary: visit 2 before fight 3 hearts 2",
            # Meaningful heal of P2 (returned at 100% -> 0%)
            "coop: next A 88 B 0 hearts 1",
            "classic: seed 33811 game 6 fight 3/7 stage 31 pair 1 9 level 5 hearts 1",
            "coop: game 6 port 0 stocks 1 sync 1 percent 95",
            "coop: game 6 port 1 stocks 1 sync 1 percent 40",
            "sanctuary: visit 3 before fight 4 hearts 1",
            # Saved Heart at Rest
            "coop: next A 95 B 40 hearts 1",
            "classic: seed 33811 game 8 fight 4/7 stage 3 pair 7 8 level 6 hearts 1",
            "coop: game 8 port 0 stocks 0 sync 0 percent 0",
            "coop: game 8 port 1 stocks 0 sync 0 percent 0",
            "coop: defeat",
            # Starting a New Run after final defeat splits into Run #2
            "play: retry after game 8",
            "classic: seed 99999 game 9 fight 1/7 stage 28 pair 2 20 level 3 hearts 2",
            "coop: game 9 port 0 stocks 1 sync 1 percent 10",
            "coop: game 9 port 1 stocks 1 sync 1 percent 20",
            "coop: victory",
            "",
        ])
        runs = pr.parse_runs(log, origin="human", play_mode="solo")
        self.assertEqual(len(runs), 2)

        r1 = runs[0]
        self.assertEqual(r1.campaign, "Classic")
        self.assertEqual(r1.difficulty, "Normal")
        self.assertEqual(r1.outcome, "defeat")
        self.assertEqual(r1.fights_reached, 4)
        self.assertEqual(r1.fights_won, 3)
        self.assertEqual(r1.total_attempts, 5)
        self.assertEqual(r1.continues, 1)
        self.assertEqual(r1.first_defeat_fight, 2)
        self.assertEqual(r1.attempts_by_fight, {1: 1, 2: 2, 3: 1, 4: 1})
        self.assertEqual(r1.starting_hearts, 2)
        self.assertEqual(r1.hearts_earned, 1)
        self.assertEqual(r1.hearts_spent, 2)
        self.assertEqual(r1.hearts_zero_benefit, 1)
        self.assertEqual(r1.total_heart_heal_pct, 100)
        self.assertEqual(r1.rests_saved, 1)
        self.assertEqual(r1.hearts_remaining, 1)
        self.assertEqual(r1.first_heart_spent_before_fight, 2)

        r2 = runs[1]
        self.assertEqual(r2.seed, 99999)
        self.assertEqual(r2.outcome, "victory")
        self.assertEqual(r2.total_attempts, 1)

    def test_adventure_branches_no_double_count_and_summit_recovery(self):
        log = "\n".join([
            "journey: Adventure seed 33811",
            "lineup: Themed goals Teamwork finale Boss Duo",
            "classic: seed 33811 game 1 fight 1/7 stage 28 pair 2 20 level 1 hearts 2",
            "coop: game 1 port 0 stocks 1 sync 1 percent 40",
            "coop: game 1 port 1 stocks 1 sync 1 percent 25",
            "journey: win 1 prize 1 recovery 0 damage 40 25 hearts 3",
            "challenge: game 1 Fast Friends earned hearts 3 total 1",
            # Split then Spring heal (-20 each)
            "journey: step 1 ballot 1 split pick 1 fight 2 stage 8 CPUs 6 1 level 1 goal 0 damage 40 25 hearts 3",
            "journey: step 1 ballot 2 agreed pick 0 fight 2 stage 8 CPUs 6 1 level 1 goal 0 damage 20 5 hearts 3",
            "sanctuary: visit 1 before fight 2 hearts 3",
            "coop: next A 20 B 5 hearts 3",
            # Fight 3 -> Cache (+1 Heart)
            "classic: seed 33811 game 3 fight 3/7 stage 31 pair 9 7 level 3 hearts 3",
            "coop: game 3 port 0 stocks 1 sync 1 percent 50",
            "coop: game 3 port 1 stocks 1 sync 1 percent 30",
            "journey: win 3 prize 0 recovery 0 damage 50 30 hearts 3",
            "journey: step 1 ballot 3 agreed pick 0 fight 4 stage 3 CPUs 3 18 level 3 goal 0 damage 50 30 hearts 4",
            "sanctuary: visit 2 before fight 4 hearts 4",
            "coop: next A 0 B 30 hearts 3",
            # Fight 5 -> Right to Captain (2 Hearts for win+goal)
            "captain: game 5 leader 3 stocks 2 1",
            "classic: seed 33811 game 5 fight 5/7 stage 3 pair 3 18 level 4 hearts 3",
            "coop: game 5 port 0 stocks 1 sync 1 percent 60",
            "coop: game 5 port 1 stocks 1 sync 1 percent 55",
            "journey: win 5 prize 2 recovery 0 damage 60 55 hearts 5",
            "challenge: game 5 Stand Together earned hearts 5 total 2",
            "journey: step 1 ballot 4 agreed pick 1 fight 6 stage 8 CPUs 1 2 level 5 goal 2 damage 60 55 hearts 5",
            "sanctuary: visit 3 before fight 6 hearts 5",
            "coop: next A 60 B 55 hearts 5",
            # Fight 6 -> Summit recovery
            "classic: seed 33811 game 7 fight 6/7 stage 8 pair 1 2 level 5 hearts 5",
            "coop: game 7 port 0 stocks 1 sync 1 percent 70",
            "coop: game 7 port 1 stocks 0 sync 0 percent 0",
            "journey: win 7 prize 0 recovery 1 damage 0 0 hearts 5",
            "",
        ])
        runs = pr.parse_runs(log, origin="scripted", play_mode="local")
        self.assertEqual(len(runs), 1)
        r = runs[0]
        self.assertEqual(r.campaign, "Adventure")
        # 1 (opener prize) + 1 (Cache) + 2 (Captain win+goal) = 4, NOT double-counted by challenge lines!
        self.assertEqual(r.hearts_earned, 4)
        self.assertEqual(r.caches_taken, 1)
        self.assertEqual(r.spring_heals, 1)
        self.assertEqual(r.spring_heal_pct, 40)
        self.assertEqual(r.summit_recoveries, 1)
        self.assertEqual(r.forks_left, 2)
        self.assertEqual(r.forks_right, 1)
        self.assertEqual(r.split_votes, 1)
        self.assertEqual(r.captain_attempts, 1)
        self.assertEqual(r.captain_wins, 1)
        self.assertEqual(r.hearts_spent, 1)
        self.assertEqual(r.total_heart_heal_pct, 50)
        self.assertEqual(r.rests_saved, 2)

    def test_adventure_shrine_and_gauntlet_are_distinct_from_spring_and_goal_income(self):
        log = "\n".join([
            "journey: Adventure seed 33811",
            "classic: seed 33811 game 1 fight 1/25 stage 28 pair 2 20 level 1 hearts 5",
            "journey: win 5 prize 0 recovery 0 damage 172 100 hearts 5",
            "journey: step 1 ballot 3 agreed pick 0 fight 6 stage 3 CPUs 6 1 level 3 goal 0 damage 0 0 hearts 5 path SHRINE",
            "journey: step 1 ballot 7 agreed pick 1 fight 14 stage 8 CPUs 1 2 level 6 goal 2 damage 60 55 hearts 5 path GAUNTLET",
            "journey: win 14 prize 3 recovery 0 damage 70 68 hearts 8",
            "challenge: game 14 Stay Close earned hearts 8 total 1",
        ])
        runs = pr.parse_runs(log, origin="scripted", play_mode="local")
        agg = pr.aggregate(runs)
        self.assertEqual((agg["shrines_taken"], agg["gauntlets_taken"]), (1, 1))
        self.assertEqual((agg["spring_heals"], agg["hearts_earned"]), (0, 3))

    def test_roguelike_third_offer_and_rerolls(self):
        log = "classic: seed 42 game 1 fight 1/7 stage 28 pair 2 20 level 1 hearts 2\n"
        log += "journey: win 1 income 5 coins 5 seed heart 0 damage 0 0 hearts 3\n"
        for b, (pick, coins, mask) in enumerate([(4, 4, 0), (2, 0, 32768), (4, 0, 32768), (3, 0, 32768)], 1):
            log += (f"journey: step 2 ballot {b} agreed pick {pick} fight 2 stage 8 CPUs 6 1 level 1 goal 0 damage 0 0 hearts 3\n"
                    f"journey: balance ballot {b} coins {coins} earned 5 upgrades {mask} seed wins 0\n")
        run, = pr.parse_runs(log, origin="scripted")
        self.assertEqual((run.shop_purchases, run.shop_saves, run.shop_rerolls), (1, 1, 2))
        self.assertEqual(run.coins_spent, 5)
        self.assertEqual(run.upgrades_acquired, ["Merchant's Crest"])
        self.assertEqual(pr.decode_upgrades(0xf000), ["Vampire Fang", "Bounty Hunter", "Twin Shield", "Merchant's Crest"])

    def test_roguelike_shop_forge_bounty_and_recovery_effects(self):
        log = "\n".join([
            "journey: Roguelike seed 33811",
            "lineup: Themed goals Teamwork finale Boss Duo",
            "classic: seed 33811 game 1 fight 1/7 stage 28 pair 2 20 level 1 hearts 2",
            "coop: game 1 port 0 stocks 1 sync 1 percent 35",
            "coop: game 1 port 1 stocks 1 sync 1 percent 20",
            "journey: effects 1 bounty 0 charm 0 bell 0",
            "journey: win 1 income 5 coins 5 seed heart 0 damage 35 20 hearts 3",
            "challenge: game 1 Fast Friends earned hearts 3 total 1",
            # Left to Shop -> buy Shared Heart (bit 3 => mask 8) for 5 coins
            "journey: step 1 ballot 1 agreed pick 0 fight 2 stage 8 CPUs 6 1 level 1 goal 0 damage 35 20 hearts 3",
            "journey: balance ballot 1 coins 5 earned 5 upgrades 0 seed wins 0",
            "journey: step 2 ballot 2 agreed pick 1 fight 2 stage 8 CPUs 6 1 level 1 goal 0 damage 35 20 hearts 3",
            "journey: balance ballot 2 coins 0 earned 5 upgrades 8 seed wins 0",
            "sanctuary: visit 1 before fight 2 hearts 3",
            "coop: next A 0 B 0 hearts 2",
            # Fight 3 -> Right to Star Forge -> pick Coin Charm (bit 6 => mask 72)
            "classic: seed 33811 game 3 fight 3/7 stage 31 pair 9 7 level 3 hearts 2",
            "coop: game 3 port 0 stocks 1 sync 1 percent 30",
            "coop: game 3 port 1 stocks 1 sync 1 percent 25",
            "journey: effects 3 bounty 2 charm 20 bell 0",
            "journey: win 3 income 3 coins 5 seed heart 1 damage 10 5 hearts 3",
            "journey: step 1 ballot 3 agreed pick 1 fight 4 stage 3 CPUs 3 18 level 4 goal 2 damage 10 5 hearts 3",
            "journey: balance ballot 3 coins 5 earned 8 upgrades 8 seed wins 0",
            "journey: step 3 ballot 4 agreed pick 0 fight 4 stage 3 CPUs 3 18 level 4 goal 2 damage 10 5 hearts 3",
            "journey: balance ballot 4 coins 5 earned 8 upgrades 72 seed wins 0",
            # Next shop: Save coins (pick 2)
            "journey: step 2 ballot 5 agreed pick 2 fight 6 stage 8 CPUs 1 2 level 5 goal 0 damage 10 5 hearts 3",
            "journey: balance ballot 5 coins 5 earned 8 upgrades 72 seed wins 0",
            "",
        ])
        runs = pr.parse_runs(log, origin="scripted", play_mode="solo")
        self.assertEqual(len(runs), 1)
        r = runs[0]
        self.assertEqual(r.campaign, "Roguelike")
        self.assertEqual(r.upgrades_acquired, ["Shared Heart", "Coin Charm"])
        self.assertEqual(r.shop_purchases, 1)
        self.assertEqual(r.shop_saves, 1)
        self.assertEqual(r.event_gifts, 1)
        self.assertEqual(r.coins_spent, 5)
        self.assertEqual(r.coins_remaining, 5)
        self.assertEqual(r.bounty_coins, 2)
        self.assertEqual(r.charm_triggers, 1)
        self.assertEqual(r.charm_heal_pct, 20)
        self.assertEqual(r.heart_seed_hearts, 1)
        # 1 (opener challenge) + 1 (Heart Seed) = 2
        self.assertEqual(r.hearts_earned, 2)
        # Shared Heart healed 35 + 20 = 55% with one Heart
        self.assertEqual(r.hearts_spent, 1)
        self.assertEqual(r.total_heart_heal_pct, 55)

    def test_privacy_and_seat_mismatch_checks(self):
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            secret_name = "play.SECRET99"
            secret_uuid = "deadbeef0123456789abcdef01234567"
            log0 = (
                "solo: P1 GC port 2, CPU level 7\n"
                "classic: seed 33811 game 1 fight 1/7 stage 28 pair 2 20 level 1 hearts 2\n"
                "coop: game 1 port 0 stocks 1 sync 1 percent 12\n"
                "coop: game 1 port 1 stocks 1 sync 1 percent 34\n"
                "journey: step 1 ballot 1 split pick 0 fight 2 stage 8 CPUs 6 1 level 1 goal 0 damage 12 34 hearts 2\n"
            )
            # Seat 1 disagrees on split pick (normal!) -> still matched
            log1_ok = log0.replace("split pick 0", "split pick 1")
            self.make_session(root, secret_name, log0, log1=log1_ok, career=f"{secret_uuid} solo\n")

            # Second session where seats actually disagree on damage
            log1_bad = log0.replace("percent 34", "percent 99")
            self.make_session(root, "play.MISMATCH", log0, log1=log1_bad)

            buf = io.StringIO()
            with redirect_stdout(buf):
                rc = pr.main(["--root", str(root)])
            self.assertEqual(rc, 0)
            text = buf.getvalue()
            self.assertIn("HUMAN (2 runs)", text)
            self.assertIn("seat mismatches 1", text)
            for forbidden in (tmp, secret_name, "play.MISMATCH", secret_uuid):
                self.assertNotIn(forbidden, text)

            # Verify JSON output is also sanitized and read-only
            jbuf = io.StringIO()
            with redirect_stdout(jbuf):
                rc = pr.main(["--root", str(root), "--json"])
            self.assertEqual(rc, 0)
            payload = json.loads(jbuf.getvalue())
            self.assertEqual(payload["summary"]["total_runs"], 2)
            self.assertEqual(payload["summary"]["seat_mismatches"], 1)
            self.assertNotIn(tmp, jbuf.getvalue())
            self.assertNotIn(secret_uuid, jbuf.getvalue())
            self.assertFalse((root / "classic.sqlite").exists())


if __name__ == "__main__":
    unittest.main()
