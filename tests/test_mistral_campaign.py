import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock

from mistral_playtest import Player, decision
from mistral_campaign import check_departure, result, Campaign
from playtest_suite import job


class CampaignTests(unittest.TestCase):
    def test_sanctuary_uses_the_balance_before_pickup_including_zero(self):
        for action,count in (("save",0),("heal",1),("save",2)):
            reply = '{"action":"%s","hearts":%d}' % (action,count)
            item = decision(reply, ("heal","save"), expected_hearts=count)
            self.assertEqual(item["hearts"],count)
            self.assertEqual(item["seen"], f"Hearts before pickup: {count}")
        for value in ("true", "null", '"1"', "1.0"):
            with self.assertRaises(ValueError):
                decision('{"action":"heal","hearts":'+value+'}', ("heal","save"), expected_hearts=1)

    def test_wrong_heart_count_cannot_trigger_pickup_or_portal(self):
        from tempfile import TemporaryDirectory
        from unittest.mock import patch
        with TemporaryDirectory() as tmp, patch("mistral_campaign.time.sleep"), patch("mistral_playtest.ask") as ask:
            game = Mock(out=Path(tmp), end=1e12)
            game.snap.return_value = Path(tmp)/"sanctuary.png"
            game.log.return_value = "sanctuary: visit 1 before fight 2 hearts 2\nsanctuary: movement ready\n"
            player = Campaign(game, SimpleNamespace(scripted=False, max_decisions=2, focus=""),
                              {"requests":0, "observations":[]})
            player.confirmed = lambda marker: True
            ask.return_value = '{"action":"heal","hearts":1}'
            with self.assertRaisesRegex(ValueError, "Heart count"):
                player.rest(dict(scene=1, fight=1), 1, 135)
            self.assertEqual(ask.call_count, 2)
            self.assertEqual(player.history, [])
            game.tap.assert_not_called()

    def test_opt_in_and_scripted(self):
        args = SimpleNamespace(live=False, record=True, decisions=14, seconds=240, campaign_seconds=1800, campaign_decisions=60)
        cmd, _, limit = job("campaign", Path("trial"), args)
        self.assertIn("--scripted", cmd)
        self.assertIn("--record", cmd)
        self.assertGreater(limit, 1800)
        args.live = True
        self.assertNotIn("--scripted", job("campaign", Path("trial"), args)[0])

    def test_campaign_budget_is_separate_from_blind_or_opener_jobs(self):
        args = SimpleNamespace(live=True, record=False, decisions=14, seconds=240,
                               campaign_seconds=1800, campaign_decisions=60)
        for name, calls, seconds in [("campaign",60,1800),("hard",14,240),("soak-001",14,240)]:
            cmd, _, timeout = job(name, Path("trial"), args)
            self.assertEqual(int(cmd[cmd.index("--max-decisions")+1]), calls)
            self.assertEqual(int(cmd[cmd.index("--max-seconds")+1]), seconds)
            self.assertEqual(timeout,seconds+40)

    def test_both_clients_must_finish_cleanly(self):
        game = Mock()
        player = Campaign(game, None, {})
        player.room = Path("room")
        clean = "netplay summary: desyncs 0 result completed\n"
        game.log.return_value = clean*2
        player.recorded(1)
        game.log.return_value = clean+"netplay summary: desyncs 1 result completed\n"
        with self.assertRaisesRegex(ValueError, "clean finish"):
            player.recorded(1)

    def test_missing_campaign_result_cannot_pass_review(self):
        import json
        from tempfile import TemporaryDirectory
        from playtest_review import summarize
        with TemporaryDirectory() as tmp:
            out = Path(tmp)
            (out/"campaign").mkdir()
            (out/"session.json").write_text(json.dumps(dict(cases=["campaign"])))
            (out/"campaign/status.json").write_text(json.dumps(dict(status="passed")))
            self.assertEqual(summarize(out),1)

    def test_campaign_spreads_updates_and_charges_discarded_replies(self):
        game = Mock()
        player = Campaign(game, SimpleNamespace(scripted=False, max_decisions=60), {})
        player.opening = Mock()
        player.burst = Mock()
        frames = iter([90, 180, 480, 510, 1200, 2400, 3000, 3600, None])
        requests = []

        def finished():
            player.last_frame = next(frames)
            return player.last_frame is None

        def choose(label, *args, **kwargs):
            requests.append(player.last_frame)
            if label == "battle":
                player.history.append("jab")
                return {"action":"jab"}
            # Simulate late replies. They still count toward the fight budget.
            return None

        player.finished, player.choose = finished, choose
        self.assertEqual(player.fight(campaign=True), ["jab"])
        self.assertEqual(requests, [None, 480, 1200, 2400])

    def test_scoped_progress(self):
        game = Mock()
        prior = "coop: game 1 port 0 stocks 0\nonline frame 3600 wall 1\n"
        game.log.return_value = prior+"online frame 210 wall 2\n"
        p = Player(game, None, {})
        p.scene = 2
        p.offset = len(prior)
        self.assertFalse(p.finished())
        self.assertEqual(p.last_frame, 210)
        game.log.return_value += "coop: game 2 port 0 stocks 1\n"
        self.assertTrue(p.finished())

    def test_result_requires_the_interactive_page(self):
        self.assertIsNone(result("coop: defeat\nLast Heart game page 16\n"))
        for event, page, outcome in [("defeat",10,"continue"),("defeat",11,"defeat"),("victory",9,"victory")]:
            self.assertEqual(result(f"coop: {event}\nLast Heart game page {page}\n"),outcome)
        self.assertEqual(result("sanctuary: visit 2 before fight 3 hearts 0\n"),"sanctuary")

    def test_heart_spends_once_and_save_carries_damage(self):
        check_departure("heal",96,2,0,1)
        check_departure("save",96,2,96,2)
        check_departure("save",55,0,55,0)
        for args in [("heal",96,2,96,1),("heal",96,2,0,0),("heal",96,0,0,0),
                     ("save",96,2,0,2),("save",96,2,96,1)]:
            with self.subTest(args=args), self.assertRaises(ValueError):
                check_departure(*args)

    def simulate(self, outcomes, *, change_retry=False, end_damage=32):
        from unittest.mock import patch
        from records import FIGHTERS

        game = Mock(path=Path("room/0/output"))
        game.wait.side_effect = lambda check, *args: check() or self.fail(args[0])
        report = dict(seed=17)
        player = Campaign(game, SimpleNamespace(), report)
        player.start = Mock(return_value=(2,2))
        player.recorded = Mock()
        player.confirmed = Mock(return_value=True)
        player.choose = Mock(return_value={"action":"retry"})
        player.rest = Mock(return_value=(32,2))
        plan = "classic: seed 17 game {} fight {}/7 stage {} pair 5 2 level 3 hearts 2\n"
        log = plan.format(1,1,31)

        def play(scene, offset, campaign):
            nonlocal log
            count = len(report["fights"])
            fight = report["fights"][-1]["fight"]
            outcome = outcomes[count-1]
            win = outcome in ("victory","sanctuary")
            log += f"coop: game {scene} port 0 stocks {int(win)} sync 1 percent {32 if win else 0}\n"
            if outcome=="sanctuary":
                log += f"sanctuary: visit {fight} before fight {fight+1} hearts 2\n"
                log += plan.format(scene+2,fight+1,31)
            elif outcome=="victory":
                log += "coop: victory\nLast Heart game page 9\n"
            elif outcome=="defeat":
                log += "coop: defeat\nLast Heart game page 11\n"
            else:
                log += f"coop: defeat\nLast Heart game page 10\nplay: continue fight {fight} after game {count}\n"
                log += plan.format(scene+1,fight,8 if change_retry else 31)
            player.offset = offset
            return ["jab"]

        def verify(*args):
            i = len(report["fights"])-1
            return dict(stage=31,opponent=FIGHTERS[5],level=3,cpu_start_damage=0,
                        start_damage=32 if i and outcomes[i-1]=="sanctuary" else 0,
                        end_damage=end_damage if outcomes[i] in ("victory","sanctuary") else 0,
                        end_stocks=int(outcomes[i] in ("victory","sanctuary")))

        game.log.side_effect = lambda: log
        player.fight = play
        with patch("mistral_campaign.time.sleep"), patch("mistral_campaign.verify_replays",side_effect=verify), \
                patch("mistral_campaign.print"), patch("full_classic.confirmed_history",return_value=log), \
                patch("full_classic.verify_results") as verify_results:
            player.run()
            losses = outcomes.count("continue") + outcomes.count("defeat")
            verify_results.assert_called_once_with(log, losses, outcomes[-1]=="victory")
        return report

    def test_defeat_is_terminal_and_retries_keep_the_encounter(self):
        report = self.simulate(["sanctuary","continue","continue","defeat"])
        self.assertEqual([r["scene"] for r in report["fights"]],[1,3,4,5])
        self.assertEqual([r["fight"] for r in report["fights"]],[1,2,2,2])
        self.assertEqual((report["continues"],report["cleared"],report["outcome"]),(2,1,"defeat"))
        with self.assertRaisesRegex(ValueError,"retry matchup"):
            self.simulate(["continue","defeat"], change_retry=True)

    def test_victory_needs_seven_wins_and_six_visits(self):
        report = self.simulate(["sanctuary"]*6+["victory"])
        self.assertEqual(report["cleared"],7)
        self.assertEqual(report["fights"][-1]["scene"],13)
        with self.assertRaisesRegex(ValueError,"Replay disagrees"):
            self.simulate(["sanctuary"],end_damage=33)
        with self.assertRaisesRegex(ValueError,"Early victory"):
            self.simulate(["victory"])

    def test_report_keeps_heart_and_retry_evidence_on_an_incomplete_run(self):
        import json
        from tempfile import TemporaryDirectory
        from playtest_review import summarize
        with TemporaryDirectory() as tmp:
            out = Path(tmp)
            (out/"campaign").mkdir()
            (out/"session.json").write_text(json.dumps(dict(cases=["campaign"])))
            info = dict(status="incomplete", length=7, cleared=1, continues=1, fights=[
                dict(scene=1, fight=1, opponent="Fox", outcome="sanctuary", choice="heal",
                     damage=86, carry=0, rest_hearts=2, remaining=1),
                dict(scene=3, fight=2, outcome="continue"), dict(scene=4, fight=2, outcome="incomplete")])
            (out/"campaign/report.json").write_text(json.dumps(info))
            self.assertEqual(summarize(out),1)
            text = (out/"report.md").read_text()
            self.assertIn("1 of 7 fights cleared", text)
            self.assertIn("heal · 86% → 0% · 2 → 1 Hearts", text)
            self.assertIn("| 3 | 2 |", text)

    def test_sanctuary_walk_and_pickup(self):
        from unittest.mock import patch
        for action, hearts, damage in [("heal",2,68),("save",2,31),("save",0,70),("save",1,0)]:
            with self.subTest(action=action, hearts=hearts, damage=damage):
                log = f"sanctuary: visit 1 before fight 2 hearts {hearts}\nsanctuary: movement ready\n"
                game = Mock()
                game.log.side_effect = lambda: log
                game.wait.side_effect = lambda check, *args: check() or self.fail(args[0])
                player = Campaign(game, None, dict(matching_replays=2))
                player.room, player.fighter, player.color = Path("room"),2,2
                player.choose = Mock(return_value=dict(action=action))
                player.confirmed = lambda marker: marker in log
                player.recorded = Mock()
                after = (0,hearts-1) if action=="heal" else (damage,hearts)

                def tap(key, *args, **kwargs):
                    nonlocal log
                    if key=="f":
                        log += "sanctuary: votes 1 1 frame 100\n"
                    elif key=="d":
                        log += "sanctuary: portal visit 1, next fight 2\n"
                        log += f"coop: next A {after[0]} B 0 hearts {after[1]}\n"

                game.tap.side_effect = tap
                pair = ((85,),{(-123,0):SimpleNamespace(damage=damage)},{(100,0):(1.,)})
                row = dict(scene=1,fight=1)
                with patch("mistral_campaign.time.sleep"), patch("mistral_campaign.replay_pair",return_value=pair), \
                        patch("mistral_campaign.session_log",side_effect=lambda path:log):
                    self.assertEqual(player.rest(row,1,damage),after)
                self.assertEqual(player.choose.call_args.args[2],("heal","save") if hearts and damage else ("save",))
                self.assertEqual(player.choose.call_args.kwargs["expected_hearts"], hearts)
                self.assertEqual([call.args[0] for call in game.tap.call_args_list],
                                 ["f","d"] if action=="heal" else ["d"])
                self.assertEqual(row["portal_scene"],2)
                self.assertEqual(player.report["matching_replays"],4)
