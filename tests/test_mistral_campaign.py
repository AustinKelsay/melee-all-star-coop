import unittest
from pathlib import Path
from types import SimpleNamespace
from unittest.mock import Mock

from mistral_playtest import Player, decision
from mistral_campaign import check_departure, result, Campaign
from playtest_suite import job


class CampaignTests(unittest.TestCase):
    draws = "[frame 4380] gx sources: draws\n[frame 4440] gx sources: draws\n"

    def test_target_rush_returns_to_heart_and_checks_reward_before_deciding(self):
        for result,count in (("cleared",1),("expired",0)):
            with self.subTest(result=result):
                game = Mock()
                game.log.return_value = ("sanctuary: visit 3 before fight 4 hearts 0\n"
                    "sanctuary: movement ready\n"+self.draws+
                    "rush: 60 -66 0 -116 10 -66 0 playing 0\n")
                player = Campaign(game, None, {})
                player.confirmed = Mock(return_value=True)
                game.wait.side_effect = lambda check,*args: check() or self.fail(args[0])
                samples = iter(["90 -108 1 -88 36 -66 1 playing 0",
                                f"120 -110 21 0 0 -66 {5 if count else 4} {result} {count}",
                                f"150 -57 1 0 0 -66 {5 if count else 4} {result} {count}",
                                f"162 -63 1 0 0 -66 {5 if count else 4} {result} {count}",
                                f"174 -63 1 0 0 -66 {5 if count else 4} {result} {count}"])
                keys = []
                def tap(key, *args, **kwargs):
                    keys.append(key)
                    if len(keys)==2:
                        self.assertEqual(key,"h")
                        self.assertIn("until",kwargs)
                        self.assertFalse(kwargs["until"]())
                        game.log.return_value += f"rush result visit 3 {result} hearts {count}\n"
                    game.log.return_value += "rush: "+next(samples)+"\n"+self.draws
                game.tap.side_effect = tap
                player.choose = Mock(side_effect=RuntimeError("decision"))
                row = dict(scene=6,fight=3)
                with self.assertRaisesRegex(RuntimeError,"decision"):
                    player.rest(row, 3, 141)
                self.assertEqual(keys, ["a","h","d","",""])
                self.assertEqual(row["rush"], result)
                self.assertEqual(row["heart_choices"], ("heal",) if count else ("save",))
                self.assertEqual(player.choose.call_args.kwargs["expected_hearts"],count)
                self.assertEqual(player.confirmed.call_args.args[0],
                                 f"rush result visit 3 {result} hearts {count}\n")

    def test_unconfirmed_or_incorrect_bonus_cannot_be_spent(self):
        for balance, error in [(1,TimeoutError),(2,ValueError)]:
            game = Mock()
            game.log.return_value = f"rush: 600 -66 0 0 0 -66 5 cleared {balance}\n"
            player = Campaign(game,None,{})
            player.confirmed = Mock(return_value=False)
            game.wait.side_effect = TimeoutError("Missing peer")
            with self.assertRaises(error):
                player.target_rush(dict(scene=6),3,0)
            game.tap.assert_not_called()

    def test_sanctuary_waits_past_the_title_card(self):
        from unittest.mock import patch
        game = Mock()
        game.log.return_value = "sanctuary: visit 1 before fight 2 hearts 2\nsanctuary: movement ready\n"
        player = Campaign(game, None, {})
        player.confirmed = lambda marker: True
        player.choose = Mock(side_effect=RuntimeError("decision"))

        def wait(check, *args):
            self.assertFalse(check())
            game.log.return_value += self.draws
            self.assertTrue(check())

        game.wait.side_effect = wait
        with patch("mistral_campaign.time.sleep"), self.assertRaisesRegex(RuntimeError,"decision"):
            player.rest(dict(scene=1,fight=1), 1, 55)

    def test_critical_damage_and_last_chances_to_heal(self):
        from mistral_campaign import sanctuary_plan
        for damage,hearts,left,choices in [
            (113,2,5,("heal",)), (100,1,6,("heal",)), (99,1,6,("heal","save")),
            (40,2,6,("save",)), (20,2,2,("heal",)), (1,1,1,("heal",)),
            (50,2,6,("heal","save")), (69,2,6,("heal","save")), (70,2,6,("heal",)),
            (0,1,1,("save",)), (120,0,1,("save",))]:
            with self.subTest(damage=damage,hearts=hearts,left=left):
                self.assertEqual(sanctuary_plan(damage,hearts,left)[0], choices)

    def test_last_heart_before_a_boss_uses_the_current_fight_not_the_scene(self):
        # Reaching the third fight after two retries made the second win scene 5.
        for fight, damage, hearts, choices in [
                (2,82,1,("heal",)), (5,70,1,("heal",)), (2,69,1,("heal","save")),
                (3,82,1,("heal","save")), (2,0,1,("save",)), (2,82,0,("save",))]:
            with self.subTest(fight=fight, damage=damage, hearts=hearts):
                game = Mock()
                game.log.return_value = (f"sanctuary: visit {fight} before fight {fight+1} hearts {hearts}\n"
                                         "sanctuary: movement ready\n"+self.draws)
                player = Campaign(game, None, {"continues":2})
                player.confirmed = Mock(return_value=True)
                player.choose = Mock(side_effect=RuntimeError("decision"))
                with self.assertRaisesRegex(RuntimeError,"decision"):
                    player.rest(dict(scene=5,fight=fight), fight, damage)
                self.assertEqual(player.choose.call_args.args[2], choices)
                self.assertEqual(player.choose.call_args.kwargs["expected_hearts"], hearts)
                game.tap.assert_not_called()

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
            game.log.return_value = "sanctuary: visit 1 before fight 2 hearts 2\nsanctuary: movement ready\n"+self.draws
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
        game.log.return_value = ""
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

    def test_guard_during_go_before_capture(self):
        game = Mock()
        game.log.return_value = "private fight countdown\n"
        game.wait.side_effect = lambda check, *args: check() or self.fail(args[0])
        def press(key, duration, *, combat, until):
            self.assertEqual(key, "r")
            self.assertFalse(until())
            game.log.return_value += "opener: 48 71 0 0 10 0 0 2 14\n"
            self.assertTrue(until())
            game.snap.assert_called_once_with("scene-001-battle")
            raise RuntimeError("ready to read")
        game.tap.side_effect = press
        player = Campaign(game, None, {})
        with self.assertRaisesRegex(RuntimeError,"ready to read"):
            player.fight(campaign=True)
        game.tap.assert_called_once()
        self.assertFalse(player.attack_sent)

    def test_early_finish_does_not_pause_a_results_screen(self):
        game = Mock()
        game.log.return_value = "coop: game 3 port 0 stocks 0 sync 0 percent 0\n"
        game.wait.side_effect = lambda check, *args: check() or self.fail(args[0])
        player = Campaign(game, SimpleNamespace(), {})
        player.attack_sent = True
        self.assertEqual(player.fight(scene=3, campaign=True), [])
        self.assertFalse(player.attack_sent)
        game.snap.assert_not_called()
        game.tap.assert_not_called()

    def test_only_an_issued_attack_requires_matching_attack_input(self):
        game = Mock()
        player = Campaign(game, None, {})
        player.fighter = 20
        game.log.return_value = "opener: 90 71 -95 -15 -20 0 1 0 29\n"
        player.burst("special")
        self.assertFalse(player.attack_sent)
        game.log.return_value += "opener: 156 71 -25 0 -20 0 0 2 14\n"
        player.burst("special")
        self.assertTrue(player.attack_sent)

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

        def verify(*args, allow_early_ko):
            self.assertTrue(allow_early_ko)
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
                     damage=86, carry=0, rest_hearts=2, remaining=1, heart_choices=["heal"],
                     first_guard_frame=0, arrival_hearts=1, rush="cleared", targets_broken=5),
                dict(scene=3, fight=2, outcome="continue",attack_verified=False),
                dict(scene=4, fight=2, outcome="incomplete")])
            (out/"campaign/report.json").write_text(json.dumps(info))
            self.assertEqual(summarize(out),1)
            text = (out/"report.md").read_text()
            self.assertIn("1 of 7 fights cleared", text)
            self.assertIn("heal · 86% → 0% · 2 → 1 Hearts", text)
            self.assertIn("test strategy", text)
            self.assertIn("Target Rush 5/5 · 1 → 2 Hearts",text)
            self.assertIn("Shield input frame 0",text)
            self.assertIn("| 3 | 2 |", text)
            self.assertEqual(text.count("Opening KO · attack untested"), 1)

    def test_portal_walk_stops_on_stalled_or_unreachable_exit(self):
        from unittest.mock import patch
        game = Mock()
        player = Campaign(game, None, {})
        game.log.side_effect = ["online frame 300 wall 1", "online frame 780 wall 9"]
        with self.assertRaisesRegex(TimeoutError, "portal"):
            player.walk_to_portal("exit")
        game.log.side_effect = None
        game.log.return_value = ""
        with patch("mistral_campaign.time.monotonic", side_effect=[1, 40]):
            with self.assertRaisesRegex(TimeoutError, "portal"):
                player.walk_to_portal("exit")
        game.wait.assert_not_called()

    def test_sanctuary_walk_and_pickup(self):
        from unittest.mock import patch
        for action, hearts, damage in [("heal",2,68),("save",2,31),("save",0,70),("save",1,0),("heal",2,113)]:
            with self.subTest(action=action, hearts=hearts, damage=damage):
                log = f"sanctuary: visit 1 before fight 2 hearts {hearts}\nsanctuary: movement ready\n"+self.draws
                game = Mock()
                game.log.side_effect = lambda: log
                def wait(check, *args):
                    nonlocal log
                    if value := check():
                        return value
                    # The vote can arrive well before the visible counter settles.
                    if "sanctuary: votes 1 1 " in log:
                        log += "sanctuary: HUD P1 0\n"+self.draws
                    return check() or self.fail(args[0])
                game.wait.side_effect = wait
                game.snap.side_effect = lambda label: self.assertIn("sanctuary: HUD P1 0\n", log)
                player = Campaign(game, None, dict(matching_replays=2))
                player.room, player.fighter, player.color = Path("room"),2,2
                player.choose = Mock(return_value=dict(action=action))
                player.confirmed = lambda marker: marker in log
                player.recorded = Mock()
                after = (0,hearts-1) if action=="heal" else (damage,hearts)

                # A slow display can take more than 15 taps to reach the portal.
                steps = 22 if damage==31 else 1
                def tap(key, *args, **kwargs):
                    nonlocal log
                    if key=="f":
                        log += "sanctuary: votes 1 1 frame 100\n"
                    elif key=="d":
                        if game.tap.call_count < steps:
                            log += f"online frame {game.tap.call_count*5} wall 1\n"
                            return
                        log += "sanctuary: portal visit 1, next fight 2\n"
                        log += f"coop: next A {after[0]} B 0 hearts {after[1]}\n"

                game.tap.side_effect = tap
                pair = ((85,),{(-123,0):SimpleNamespace(damage=damage)},{(100,0):(1.,)})
                row = dict(scene=1,fight=1)
                with patch("mistral_campaign.time.sleep"), patch("mistral_campaign.replay_pair",return_value=pair), \
                        patch("mistral_campaign.session_log",side_effect=lambda path:log):
                    self.assertEqual(player.rest(row,1,damage),after)
                choices = ("heal","save") if hearts and damage>=50 else ("save",)
                self.assertEqual(player.choose.call_args.args[2], ("heal",) if damage==113 else choices)
                self.assertEqual(player.choose.call_args.kwargs["expected_hearts"], hearts)
                self.assertEqual([call.args[0] for call in game.tap.call_args_list],
                                 ["f","d"] if action=="heal" else ["d"]*steps)
                self.assertEqual(row["portal_scene"],2)
                self.assertEqual(player.report["matching_replays"],4)
