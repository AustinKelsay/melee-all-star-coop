import shutil
import tempfile
import unittest
from pathlib import Path

import records


def event(game, *, run=1, fight=None, alive=2, bonus=0, hearts=2, seed=12, sweep=0, rules="0 0 0 0"):
    fight = fight or game
    won = int(fight == 7 and alive > 0)
    return (f"record: v1 {game} {run} {seed} {fight} 7 {alive} {bonus} {hearts} "
            f"{won} {sweep} {rules}\n")


class Records(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.room = self.root / "arena" / "play.abcdef"
        for seat in ("0", "1"):
            (self.room / seat).mkdir(parents=True)
        self.log = self.room / "0" / "output"

    def test_game_menu_career(self):
        from launcher.home import career_text
        blank = career_text(self.root).splitlines()
        self.assertEqual(blank[0], "0 0 1")
        self.assertEqual(len(blank), 14)
        self.assertIn("Starlight", blank[8])
        records.register(self.root, self.room, "7-easy-12", "solo")
        self.log.write_text("".join(event(i) for i in range(1, 8)))
        saved = career_text(self.root).splitlines()
        self.assertTrue(int(saved[0].split()[0]) & 2)
        self.assertGreater(int(saved[0].split()[2]), 1)
        self.assertIn("1 clears", saved[1])
        self.assertIn("Unlocked", saved[10])
        self.assertIn("Victory", saved[14])
        from launcher.continuous import next_sky
        next_sky(self.root)
        self.assertNotEqual(records.career_summary(self.root)["sky"]["current"], 0)
        self.assertIn("Unlocked", career_text(self.root).splitlines()[8])
        self.assertNotIn(str(self.root), "\n".join(saved))

    def test_true_solo_local_settings_and_records(self):
        from native.invite import classic_settings, invite, local_settings
        base = "7-easy-33811-curated-vanilla"
        self.assertEqual(local_settings(base, "cpu", "1v1"), base)
        self.assertEqual(local_settings(base, "pro", "outnumbered"), base)
        for fmt, scaling in enumerate(("1v1", "outnumbered"), 1):
            spec = local_settings(base, "none", scaling)
            self.assertEqual(spec, base + "-off-shuffle-classic-elite-classic-off-std-bosses-standard-" + scaling)
            self.assertEqual(classic_settings(spec), spec)
            with self.assertRaises(ValueError):
                invite("sdp", "build", False, False, False, spec)
            with self.assertRaises(ValueError):
                local_settings(spec, "cpu", scaling)
            # The solo Sanctuary fixture won its first game as Fox.
            line = (b"record: v13 1 1 33811 1 7 1 1 3 0 0 0 0 1 0 0 0 0 0 0 15 -1 -1 0 "
                    b"0 0 0 0 0 1 1 93 13 0 0 0 0 0 2 -1 " + str(fmt).encode())
            f = records.parse_record(line)
            self.assertTrue(f.follows(None))
            self.assertEqual(tuple(f), tuple(map(int, line.split()[2:])))
            self.assertIn("PARTNER=none SOLO_SCALING=" + scaling, records.replay_command("solo", f))
            for key in ("p1_deaths", "p2_deaths", "p2_dealt", "p2_pick", "pro_partner", "guest"):
                bad = f._replace(**{key: 1})
                self.assertIsNone(records.parse_record(("record: v13 " + " ".join(map(str, bad))).encode()))
            self.assertIsNone(records.parse_record(line[:-1] + b"3"))
            card = records._recent_run("solo", [f])["runCard"]
            from launcher.modes import decode_run_code, to_classic_spec
            cfg = decode_run_code(card["runCode"])
            self.assertEqual((cfg["partner_mode"], cfg["solo_scaling"]), ("none", scaling))
            self.assertEqual(to_classic_spec(cfg, play_kind="solo"), spec)
            self.assertEqual(card["team"], "Solo (1v1)" if fmt == 1 else "Solo (Outnumbered)")
            self.assertIn("Run Code LHRUN.4.", card["cardText"])
            self.assertEqual(card["soloFormat"], fmt)
            self.assertEqual(card["teamStats"]["totals"]["saved"], 1)
            self.assertNotIn("P2", card["cardText"])
            self.assertNotIn("CPU", card["cardText"])
        with self.assertRaises(ValueError):
            local_settings(base, "none", "invalid")

    def test_v13_solo_clears_persist_as_single_player_roguelike_cards(self):
        from launcher.modes import decode_run_code
        records.register(self.root, self.room, "7-hard-42", "solo")
        self.log.write_text("".join(
            f"record: v13 {(fmt-1)*7+i} {fmt} 42 {i} 7 1 0 2 {int(i==7)} {int(i==7)} "
            f"2 0 0 0 2 1 2 0 0 15 {2 if i==7 else -1} -1 0 2 0 1052672 0 0 "
            f"1 2 150 65 0 0 0 0 0 2 -1 {fmt}\n"
            for fmt in (1, 2) for i in range(1, 8)))
        career = records.career_summary(self.root)
        shutil.rmtree(self.root / "arena")
        self.assertEqual(records.career_summary(self.root), career)
        self.assertEqual(career["totals"]["clears"], 2)
        self.assertEqual(career["clearWall"]["mask"], 1 << 2)
        self.assertEqual(len(career["personalBests"]), 2)
        self.assertNotIn("Boss Duo", " ".join(career["personalBests"]))
        self.assertIn("Solo goals, Boss finale", records.main_view(self.root))
        for run, scaling in zip(career["recentRuns"], ("outnumbered", "1v1"), strict=True):
            self.assertEqual(run["fighters"], ["Fox"])
            self.assertEqual(run["config"]["solo_scaling"], scaling)
            self.assertEqual(decode_run_code(run["runCard"]["runCode"]), run["config"])
            self.assertEqual(run["teamStats"]["totals"]["saved"], 7)
            for text in ("P1 Fox · 14 KOs", "1050% dealt", "455% taken", "0 deaths", "7 saved",
                         "Finisher", "Clean Sweep", "Cursed Clear", "Vampire Fang", "Blood Oath",
                         "Crimson Pact", "Seed 42", "Run Code LHRUN.4."):
                self.assertIn(text, run["cardText"])
            self.assertNotIn("P2", run["cardText"])

    def test_empty_career_has_all_goals_and_menu_fighters(self):
        import re
        data = records.career_summary(self.root)
        self.assertIsNone(data["latestRunCard"])
        self.assertFalse((self.root / "records").exists())
        self.assertEqual(len(data["medals"]), 9)
        self.assertTrue(all(m["description"] and m["earned"] is False for m in data["medals"]))
        self.assertEqual([f["id"] for f in data["finales"]], ["elite", "encore", "boss"])
        self.assertFalse(any(f["cleared"] for f in data["finales"]))
        self.assertEqual(data["personalBests"], [])
        self.assertFalse(any(data["totals"].values()))
        header = (Path(__file__).resolve().parents[1] / "src/roster.hpp").read_text()
        names = re.findall(r'"([^"]+)"', header)
        self.assertEqual(data["clearWall"], dict(total=26, clearedCount=0, mask=0, fighters=[
            dict(id=i, name=name, cleared=False) for i, name in enumerate(names)]))

    def test_meteor_requires_three_different_finales(self):
        from types import SimpleNamespace
        for endings in ({0, 1}, {1, 2}, {0, 2}, {0, 1, 2}):
            career = SimpleNamespace(milestones=[], fighters=0, endings=endings)
            sky = records._sky(self.root, career)["options"][5]
            self.assertEqual(sky["unlocked"], len(endings) == 3)

    def test_sky_unlocks_require_confirmed_credit_and_are_atomic(self):
        from unittest.mock import patch
        path = self.root / "records/sky"
        sky = records.career_summary(self.root)["sky"]
        self.assertEqual([s["name"] for s in sky["options"]],
                         ["Starlight", "Aurora", "Sunrise", "Eclipse", "Golden Zenith", "Meteor Shower"])
        self.assertEqual([s["unlocked"] for s in sky["options"]], [True, False, False, False, False, False])
        self.assertTrue(all(s["unlockHint"] for s in sky["options"][1:]))
        for invalid in (1, 2, 3, 4, 5, -1, "0", True, None):
            with self.assertRaises(ValueError):
                records.set_sky(self.root, invalid)
        self.assertFalse(path.exists())
        self.assertEqual(records.set_sky(self.root, 0)["current"], 0)
        for value in (b"4", b"10", b"\xff", b""):
            path.write_bytes(value)
            self.assertEqual(records.career_summary(self.root)["sky"]["current"], 0)
        records.register(self.root, self.room, "7-easy-12", "solo")
        self.log.write_text(event(1, bonus=1, rules="0 0 0 0 0 0 2").replace("v1", "v4"))
        self.assertEqual(records.set_sky(self.root, 1)["current"], 1)
        with self.assertRaises(ValueError):
            records.set_sky(self.root, 3)
        with self.log.open("a") as out:
            for i in range(2, 8):
                out.write(event(i, sweep=int(i == 7), rules="0 0 0 0 0 0 2").replace("v1", "v4"))
        with patch.object(Path, "replace", side_effect=OSError("busy")), self.assertRaises(OSError):
            records.set_sky(self.root, 4)
        self.assertEqual(path.read_bytes(), b"1")
        self.assertEqual(list(path.parent.glob("*.tmp")), [])
        for sky_id in (2, 3, 4):
            self.assertEqual(records.set_sky(self.root, sky_id)["current"], sky_id)
            self.assertEqual(path.read_text(), str(sky_id))
            self.assertEqual(records.career_summary(self.root)["sky"]["current"], sky_id)

    def test_recent_runs_newest_confirmed_first_across_sessions_and_after_log_removal(self):
        from launcher.modes import normalize_config, to_classic_spec
        records.register(self.root, self.room, "7-easy-12", "native")
        self.log.write_text("".join(event(i, run=i, fight=1, seed=i) for i in range(1, 13)))
        self.assertEqual([r["seed"] for r in records.career_summary(self.root)["recentRuns"]],
                         list(range(12, 2, -1)))
        other = self.room.with_name("play.aaaa")
        other.mkdir()
        records.register(self.root, other, "7-hard-0", "solo")
        log = other / "campaign.log"
        def modified(i):
            picks = "2 9" if i == 7 else "-1 -1"
            return event(i, seed=0, rules=f"2 3 8 3 1 3 2 1 3 97 {picks} 5").replace("v1", "v9")
        log.write_text("".join(modified(i) for i in range(1, 8)) + event(9, run=2, fight=2))
        data = records.career_summary(self.root)["recentRuns"]
        self.assertEqual(len(data), 10)
        recent = data[0]
        cfg = recent["config"]
        legacy = dict(mode="solo", modeLabel="Solo + Pro", difficulty="Hard", length=7,
                      wins=7, victory=True, seed=0, fighters=["Fox", "Marth"], config=cfg)
        self.assertEqual({key: recent[key] for key in legacy}, legacy)
        self.assertEqual(cfg, normalize_config(cfg))
        self.assertEqual((cfg["mode"], cfg["partner"], cfg["partner_level"]), ("allstar", 9, "pro"))
        self.assertEqual(to_classic_spec(cfg, mutual_models=2),
                         "7-hard-0-variety-dynamic+-scrambles-themed-doubles-boss-classic-frequent:61-ff0:kb150")
        self.assertFalse(data[1]["victory"])
        self.assertEqual(data[1]["fighters"], [])
        self.assertEqual(data[1]["seed"], 12)
        shutil.rmtree(self.root / "arena")
        self.assertEqual(records.career_summary(self.root)["recentRuns"], data)

    def test_recent_runs_recreate_recorded_rival_roster_after_plus_upgrade(self):
        from launcher.modes import decode_run_code, encode_run_code, to_classic_spec
        records.register(self.root, self.room, "7-easy-12", "local")
        self.log.write_text("".join(event(i+1, run=i+1, fight=1, rules=f"3 1 {i} 0 2 3 2").replace("v1", "v4")
                                    for i in range(len(records.AI))))
        data = records.career_summary(self.root)["recentRuns"]
        for ai, run in zip(records.AI, reversed(data), strict=True):
            cfg = run["config"]
            self.assertEqual(cfg["mode"], "doubles")
            self.assertEqual(decode_run_code(encode_run_code(cfg)), cfg)
            self.assertEqual(to_classic_spec(cfg, mutual_models=2),
                             f"7-veryhard-12-competitive-{ai.lower()}-off-captains-doubles-boss")

    def test_campaign_credit_survives_logs_and_restores_guest_rules(self):
        from launcher.modes import to_classic_spec
        from native.invite import classic_settings
        for campaign, mode, path in ((0, "solo", "0/output"), (1, "local", "0/campaign.log"),
                                     (2, "guest", "1/output"), (2, "native", "campaign.log")):
            name = ("classic", "adventure", "roguelike")[campaign]
            spec = f"7-easy-12-competitive-vanilla-off-shuffle-doubles-boss-{name}-off-ff0"
            room = self.room.with_name("play." + mode)
            log = room / path
            log.parent.mkdir(parents=True)
            records.register(self.root, room, spec, mode)
            guest = int(mode == "guest")
            with log.open("wb") as out:
                out.write(b"\xff\x00unrelated output\r\n")
                for n in range(1, 8):
                    picks = "2 20" if n == 7 else "-1 -1"
                    gear = 65535 if campaign == 2 and n == 7 else 0
                    rules = f"0 1 1 0 0 3 2 0 0 15 {picks} 1 {campaign} {guest} {gear}"
                    out.write(event(n, bonus=int(n < 3), rules=rules).replace("v1", "v10").replace("\n","\r\n").encode())
            data = records.career_summary(self.root)
            recent = data["recentRuns"][0]
            self.assertEqual(recent["mode"], mode)
            self.assertEqual(recent["config"]["mode"], name if campaign else "doubles")
            self.assertEqual(classic_settings(to_classic_spec(recent["config"])), spec)
            self.assertEqual(data["clearWall"]["mask"], 4 if not campaign else 4 | (1 << 20))
        self.assertEqual(data["byMode"]["classic"], dict(runs=1, clears=1, wins=7, bestProgress=7))
        self.assertEqual(data["byMode"]["adventure"], data["byMode"]["classic"])
        self.assertEqual(data["byMode"]["roguelike"], dict(runs=2, clears=2, wins=14, bestProgress=7))
        self.assertEqual(data["totals"]["wins"], 28)
        self.assertEqual(len(data["personalBests"]), 4)
        self.assertEqual([m["name"] for m in data["medals"] if m["earned"]],
                         ["Teamwork", "First clear", "Double Act", "Trailblazer", "Buildcraft"])
        self.assertEqual(int(records.main_view(self.root, lobby=True).split("|")[0]), 1|2|32|256|512|1024)
        self.assertTrue(data["sky"]["options"][3]["unlocked"])
        self.assertEqual(len(data["roguelikeBuilds"]), 2)
        build = data["roguelikeBuilds"][0]
        self.assertEqual(len(build["upgrades"]), 16)
        self.assertEqual(build["upgrades"][-1], "Merchant's Crest")
        self.assertCountEqual(build["synergies"], ["Juggernaut", "Last Stand", "Second Serving",
                                                    "Blood Rush", "Golden Age"])
        self.assertIn("MODE=roguelike", records.main_view(self.root))
        shutil.rmtree(self.root / "arena")
        self.assertEqual(records.career_summary(self.root), data)

    def test_one_team_has_separate_bests_and_builds_preserve_market_bit_order(self):
        import re
        header = (Path(__file__).resolve().parents[1] / "src/market.hpp").read_text()
        self.assertEqual(list(records.UPGRADES), re.findall(r'case Good::\w+: +return \{"([^"]+)"', header)[:24])
        records.register(self.root, self.room, "7-easy-12", "solo")
        # Repeat the same settings across campaigns. Last Stand has two recipes.
        with self.log.open("w") as log:
            for i, (campaign, mask) in enumerate(((0, 0), (1, 0), (2, 0), (2, 2052), (2, 2176))):
                for n in range(1, 8):
                    picks = "9 2" if n == 7 else "-1 -1"
                    rules = f"0 0 0 0 0 0 0 0 0 15 {picks} 0 {campaign} 0 {mask if n == 7 else 0}"
                    log.write(event(7*i+n, run=i+1, fight=n, rules=rules).replace("v1", "v10"))
        data = records.career_summary(self.root)
        self.assertEqual(len(data["personalBests"]), 3)
        self.assertEqual([b["synergies"] for b in data["roguelikeBuilds"]], [["Last Stand"], ["Last Stand"], []])
        self.assertEqual(data["clearWall"]["mask"], 1 << 9)

    def test_summit_goals_earn_medals_but_no_bonus_hearts(self):
        records.register(self.root, self.room, "25-easy-12", "local")
        with self.log.open("w") as log:
            for n in range(1, 17):
                log.write(f"record: v10 {n} 1 12 {n} 25 2 {int(n in (8,16))} 2 0 0 "
                          "0 0 0 0 0 3 0 0 0 15 -1 -1 0 1 0 0\n")
        self.assertEqual(records.main_view(self.root, lobby=True),
                         "33|0|16 wins   /   0 clears   /   0 bonus Hearts")
        self.assertTrue(records.career_summary(self.root)["sky"]["options"][1]["unlocked"])

    def test_every_version_persists_after_log_removal(self):
        records.register(self.root, self.room, "7-easy-12", "solo")
        rules = ["0 0 0 0", "0 0 0 0 1", "0 0 0 0 1 1", "0 0 0 0 1 1 2"]
        rules.extend(rules[3] + tail for tail in (" 1", " 0 1 15", " 0 2 16"))
        # The v8 suffix appears on the victory only.
        rules.append(rules[6] + " 2 9")
        rules.extend([rules[6] + " -1 -1 1", rules[6] + " -1 -1 0 1 0 0"])
        rules.extend([rules[9] + " 2 1", rules[9] + " 0 0 0 0 0 0 0 0 0 0 0 -1 -1"])
        expected = []
        with self.log.open("w") as log:
            for version, rule in enumerate(rules, 1):
                for n in range(1, 8 if version == 8 else 2):
                    v = 7 if version == 8 and n < 7 else version
                    line = event(len(expected)+1, run=version, fight=n, rules=rules[v-1]).replace("v1", f"v{v}")
                    expected.append(records.parse_record(line.strip().encode()))
                    log.write(line)
        summary = records.career_summary(self.root)
        self.assertEqual(summary["totals"]["runs"], 12)
        self.assertEqual(summary["totals"]["wins"], 18)
        self.assertEqual(summary["recentRuns"][4]["fighters"], ["Fox", "Marth"])
        self.assertIn("Fox", summary["recentRuns"][4]["cardText"])
        shutil.rmtree(self.root / "arena")
        self.assertEqual([f for run in records._load_career(self.root).runs.values() for f in run], expected)
        self.assertEqual(records.career_summary(self.root), summary)

    def test_v12_attempt_stats_and_run_cards(self):
        from launcher.modes import decode_run_code
        records.register(self.root, self.room, "7-easy-12", "solo")
        base = "0 1 7 0 2 0 2 0 0 15 -1 -1 0 2 0"
        loss = f"{base} 0 0 0 1 1 110 90 1 0 45 170 1 2 20"
        win = f"{base} 16777215 0 0 1 2 60 10 0 1 30 50 0 2 20"
        missing = f"{base} 16777215 0 0 0 0 0 0 0 0 0 0 0 2 20"
        self.log.write_text((event(1, alive=0, rules=loss) + event(2, fight=1, rules=win)
                             + event(3, fight=2, rules=missing)).replace("v1", "v12"))
        data = records.career_summary(self.root)
        recent = data["recentRuns"][0]
        stats = recent["teamStats"]
        self.assertEqual(stats["p1"], dict(fighter="Fox", kos=3, dealt=170, taken=100, deaths=1,
                                           saved=1, fightsRecorded=2))
        self.assertEqual(stats["p2"], dict(fighter="Falco", kos=1, dealt=75, taken=220, deaths=1,
                                           saved=1, fightsRecorded=2))
        self.assertEqual(stats["totals"], dict(kos=4, dealt=245, taken=320, deaths=2, saved=2, fightsRecorded=2))
        self.assertEqual(recent["fighters"], ["Fox", "Falco"])
        self.assertEqual(data["clearWall"]["mask"], 0)
        self.assertEqual(data["roguelikeBuilds"], [])
        self.assertEqual(recent["build"]["cursed"], ["Blood Oath", "Fragile Crown", "Greed Pact", "Soul Tax"])
        self.assertEqual(recent["build"]["synergies"], ["Juggernaut", "Last Stand", "Blood Rush", "Second Serving",
                         "Golden Age", "Unbreakable", "Crimson Pact", "High Roller", "Overdrive"])
        self.assertEqual(data["latestRunCard"], recent["runCard"])
        self.assertEqual(decode_run_code(recent["runCard"]["runCode"]), recent["config"])
        self.assertIn("2/3 attempts", recent["cardText"])
        self.assertNotIn("Cursed Clear", recent["cardText"])
        with self.log.open("a") as log:
            for n in range(3, 8):
                rule = win if n < 7 else win.replace("-1 -1", "2 20")
                log.write(event(n+1, fight=n, rules=rule, hearts=3).replace("v1", "v12"))
        data = records.career_summary(self.root)
        recent = data["recentRuns"][0]
        self.assertEqual(data["clearWall"]["mask"], 4)
        self.assertEqual(data["roguelikeBuilds"][0]["synergies"], recent["build"]["synergies"])
        self.assertEqual(data["roguelikeBuilds"][0]["cursed"], recent["build"]["cursed"])
        for text in ("Roguelike", "Victory", "7/7", "Easy", "P1 Fox", "P2 Falco", "13 KOs", "470% dealt",
                     "150% taken", "1 death", "6 saved", "Seed 12", "LHRUN.", "Cursed Clear", "Blood Oath",
                     "Overdrive", "High Roller"):
            self.assertIn(text, recent["cardText"])
        with self.log.open("a") as log:
            log.write(event(9, run=2, fight=1, rules=missing).replace("v1", "v12"))
        last = records.career_summary(self.root)["recentRuns"][0]
        self.assertEqual(last["teamStats"]["p1"]["fightsRecorded"], 0)
        self.assertNotIn("0 KOs", last["cardText"])
        self.assertEqual(last["highlights"], [])
        self.log.unlink()
        self.assertEqual(records.career_summary(self.root)["recentRuns"][1], recent)

    def test_v12_guest_keeps_seat_order_across_continue_and_earns_highlights(self):
        records.register(self.root, self.room, "7-easy-12", "guest")
        with (self.room / "1/output").open("w") as log:
            for game in range(1, 9):
                credit = "20 2" if game == 8 else "-1 -1"
                score = "1 0 50 95 1 1 100 45 1" if game == 2 else "1 0 0 0 0 2 0 0 0"
                rules = f"0 0 0 0 0 0 0 0 0 15 {credit} 0 0 1 0 0 0 {score} 20 2"
                log.write(event(game, fight=game-int(game > 2), alive=0 if game == 2 else 2,
                                rules=rules, hearts=3).replace("v1", "v12"))
        card = records.career_summary(self.root)["latestRunCard"]
        self.assertEqual(card["fighters"], ["Falco", "Fox"])
        self.assertEqual(card["teamStats"]["p2"]["kos"], 15)
        self.assertEqual(card["highlights"], ["P2 KO Leader", "P2 Damage Engine", "P2 Untouchable",
                                              "Clutch Survivor", "Heart Saver"])

    def test_v12_synergy_recipes_require_both_parts(self):
        for left, right, name in [(17, 10, "Unbreakable"), (20, 12, "Crimson Pact"),
                                  (21, 6, "High Roller"), (21, 15, "High Roller"), (16, 8, "Overdrive")]:
            for bit in (left, right):
                self.assertEqual(records._build(1 << bit)["synergies"], [])
            self.assertEqual(records._build(1 << left | 1 << right)["synergies"], [name])

    def test_v12_boss_slayer_and_highlights(self):
        records.register(self.root, self.room, "7-easy-12-competitive-dynamic-off-captains-classic-boss-bossrush", "local")
        with self.log.open("w") as log:
            for n in range(1, 8):
                credit = "2 9" if n == 7 else "-1 -1"
                rules = f"0 1 7 0 2 0 2 0 0 15 {credit} 0 3 0 0 2 0 1 1 50 20 0 1 20 70 0 2 9"
                log.write(event(n, sweep=int(n == 7), rules=rules, hearts=1).replace("v1", "v12"))
        data = records.career_summary(self.root)
        self.assertEqual(data["byMode"]["bossrush"], dict(runs=1, wins=7, clears=1, bestProgress=7))
        self.assertEqual(data["medals"][-1], dict(name="Boss Slayer", description="Win a Run in Boss Rush.", earned=True))
        self.assertEqual(int(records.main_view(self.root, lobby=True).split("|")[0]), 2 | 16 | 256 | 2048)
        recent = data["recentRuns"][0]
        self.assertEqual(recent["config"]["mode"], "bossrush")
        self.assertIn("Boss Rush", recent["cardText"])
        self.assertEqual(recent["highlights"], ["Co-MVPs", "P1 Damage Engine", "Untouchable",
                                                 "Clutch Survivor", "Clean Sweep"])

    def test_v12_fight_build_and_picks(self):
        base = b"record: v12 1 1 42 1 7 2 0 2 0 0 0 0 0 0 0 2 0 0 0 15 -1 -1 0 "
        stats = b" 1 1 10 0 0 1 10 0 0 9 20"
        rogue = base + b"2 0 16777215 0 0" + stats
        self.assertEqual(tuple(records.parse_record(rogue)), tuple(map(int, rogue.split()[2:])) + (0,))
        self.assertEqual(records.parse_record(rogue).upgrades, (1 << 24) - 1)
        rush_default = records.parse_record(base + b"3 0 0 0 0" + stats)
        self.assertEqual(rush_default.campaign, 3)
        self.assertIn("MODIFIERS=", records.replay_command("local", rush_default))
        self.assertNotIn("MODIFIERS=std-all-standard", records.replay_command("local", rush_default))
        self.assertEqual(records.parse_record(base + b"3 1 0 2 0" + stats).campaign, 3)
        bad_deaths = b" 1 1 10 0 0 1 10 0 1 9 20"
        for line in (rogue[:-3], rogue + b" 0", rogue[:-2] + b"26", rogue.replace(b"16777215", b"16777216"),
                     base + b"3 0 1 0 0" + stats, base + b"2 0 0 0 0" + bad_deaths):
            self.assertIsNone(records.parse_record(line))

    def test_v11_preserves_ai_settings_in_history_and_replay(self):
        records.register(self.root, self.room, "7-easy-12", "solo")
        raw = event(1, rules="0 0 3 0 0 0 0 0 0 15 -1 -1 0 0 0 0").replace("v1", "v10").strip()
        old = records.parse_record(raw.encode())
        self.assertEqual((old.boss_mode, old.pro_speed), (0, 0))
        prefix = raw.replace("v10", "v11")
        for suffix in ("", " 0 0", " 1", " 2 3", " 1 0 1"):
            self.assertIsNone(records.parse_record((prefix + suffix).encode()))
        line = prefix + " 2 1"
        self.log.write_text(line + "\n")
        f = records.parse_record(line.encode())
        self.assertNotEqual(f.rules, old.rules)
        self.assertIn("MODIFIERS=std-all-chill", records.replay_command("solo", f))
        cfg = records.career_summary(self.root)["recentRuns"][0]["config"]
        self.assertEqual((cfg["boss_mode"], cfg["pro_speed"]), ("all", "chill"))

    def test_v10_rejects_bad_suffixes_and_cross_seat_or_campaign_credit(self):
        def line(n, suffix):
            return event(n, rules=f"0 0 0 0 0 0 0 0 0 15 {suffix}").replace("v1", "v10").encode()
        for suffix in ("-1 -1 0 0 0 0", "2 26 0 1 0 0", "2 3 6 0 0 0", "2 3 0 3 0 0",
                       "2 3 0 2 2 0", "2 3 0 1 0 1", "2 3 0 2 0 65536", "2 3 0 2 0"):
            self.assertIsNone(records.parse_record(line(7, suffix).strip()), suffix)
        for suffix in ("2 3 0 1 0 0", "-1 -1 0 2 0 1"):
            self.assertIsNone(records.parse_record(line(1, suffix).strip()))
        records.register(self.root, self.room, "7-easy-12", "guest")
        self.log.write_bytes(line(1, "-1 -1 0 2 1 0"))
        guest = self.room / "1/output"
        guest.write_bytes(event(1).encode() + line(1, "-1 -1 0 2 0 0"))
        self.assertFalse(records.career_summary(self.root)["recentRuns"])
        with guest.open("ab") as out:
            out.write(line(1, "-1 -1 0 2 1 0") + line(2, "-1 -1 0 1 1 0"))
        self.assertEqual(records.career_summary(self.root)["byMode"]["roguelike"]["wins"], 1)

    def test_guest_registration_rejects_preexisting_output_and_rehearsal(self):
        with self.assertRaises(ValueError):
            records.register(self.root, self.room, "", "guest")
        (self.room / "1/output").touch()
        with self.assertRaises(ValueError):
            records.register(self.root, self.room, "7-easy-12", "guest")
        self.assertFalse((self.room / "career").exists())

    def test_clear_wall_uses_only_complete_victories_and_registered_humans(self):
        def finish(mode, picks, version="v8", first=1):
            room = self.room.with_name("play." + mode + version + str(first) + picks.replace(" ", ""))
            (room / "0").mkdir(parents=True)
            records.main_view(self.root, (room, "7-easy-12", mode))
            with (room / "0/output").open("w") as log:
                for i in range(first, 8):
                    suffix = f" 0 0 15 {picks}" if i == 7 and version == "v8" else ""
                    log.write(event(i, rules="0 0 0 0 0 3 0" + suffix).replace("v1", version if suffix else "v4"))
            return records.main_view(self.root, lobby=True).split("|")

        # Old payloads still earn finale marks but cannot identify fighters.
        self.assertEqual(finish("solo", "", "v4")[:2], ["66", "0"])
        self.assertEqual(finish("native", "2 20", first=7)[1], "0")
        self.assertEqual(finish("solo", "0 20")[1], "1")
        self.assertEqual(finish("local", "0 25")[1], str(1 | 1 << 25))
        expected = str(1 | 1 << 25 | 1 << 2 | 1 << 20)
        self.assertEqual(finish("native", "2 20")[1], expected)
        data = records.career_summary(self.root)
        wall = data["clearWall"]
        self.assertEqual((wall["clearedCount"], wall["mask"]), (4, int(expected)))
        self.assertEqual([f["id"] for f in wall["fighters"] if f["cleared"]], [0, 2, 20, 25])
        self.assertEqual([m["name"] for m in data["medals"] if m["earned"]], ["First clear"])
        self.assertEqual([f["id"] for f in data["finales"] if f["cleared"]], ["elite"])
        self.assertEqual(data["totals"], dict(runs=4, clears=4, wins=28, fights=28, bestProgress=7))
        self.assertEqual(len(data["personalBests"]), 3)
        self.assertIn("7/7", data["personalBests"][0])
        with self.assertRaises(ValueError):
            records.set_sky(self.root, 4)
        expected = str(int(expected) | 1 << 9)
        self.assertEqual(finish("solo", "9 20")[1], expected)
        self.assertEqual(records.set_sky(self.root, 4)["current"], 4)
        shutil.rmtree(self.root / "arena")
        self.assertEqual(records.main_view(self.root, lobby=True).split("|")[1], expected)
        self.assertIn("Fighters cleared   5/26", records.main_view(self.root))

    def test_v8_keeps_special_rules_and_rejects_invalid_fighter_ids(self):
        def record(picks):
            return event(7, rules=f"0 4 8 3 2 0 2 1 2 127 {picks}").replace("v1", "v8").strip().encode()
        self.assertEqual(records.parse_record(record("25 0")).rules[-3:], (1, 2, 127))
        for picks in ("26 0", "0 26", "0", "-1 25", "2 2 2"):
            self.assertIsNone(records.parse_record(record(picks)))

    def test_modified_classic_keeps_credit_and_separate_replayable_bests(self):
        spec = "7-easy-12-curated-competitive-off-shuffle-classic-elite-classic-off-ff0:kb150"
        records.main_view(self.root, (self.room, spec, "solo"))
        def modified(n, picks="-1 -1", bits=5):
            return event(n, rules=f"0 0 0 0 0 0 0 0 0 15 {picks} {bits}").replace("v1", "v9")
        self.log.write_text("".join(modified(n) for n in range(1, 7)) + modified(7, "2 20") +
                            event(8, run=2, fight=1))
        data = records.career_summary(self.root)
        self.assertEqual(data["clearWall"]["mask"], 1 << 2)
        self.assertEqual(len(data["personalBests"]), 2)
        summary = records.main_view(self.root)
        self.assertIn("8 wins   /   1 clear", summary)
        self.assertIn("Fighters cleared   1/26", summary)
        self.assertEqual(summary.count("make solo "), 2)
        self.assertIn("MODIFIERS=ff0:kb150", summary)
        for i, token in enumerate(("ff0", "kb125", "ff0:kb125", "kb150", "ff0:kb150"), 1):
            fight = records.parse_record(modified(1, bits=i).strip().encode())
            self.assertIn("MODIFIERS=" + token, records.replay_command("solo", fight))
        for bad in (modified(1, bits=0), modified(1, bits=6), modified(7, "-1 2"), modified(7, "26 2")):
            self.assertIsNone(records.parse_record(bad.strip().encode()))

    def test_double_act_needs_two_in_one_doubles_run(self):
        init = (self.room, "7-easy-12-curated-competitive-off-shuffle-doubles", "native")
        self.assertEqual(records.main_view(self.root, init, lobby=True), "0|0|")
        def fight(game, run, n, bonus=0, alive=2, goals=3):
            return event(game, run=run, fight=n, alive=alive, bonus=bonus,
                         rules=f"0 0 0 0 0 {goals} 0").replace("v1","v4")
        self.log.write_text(fight(1,1,1,1,goals=1)+fight(2,1,2,1,goals=1)+
                            fight(3,2,1,1)+fight(4,3,1,1)*2+fight(5,3,2,alive=0))
        self.assertTrue(records.main_view(self.root,lobby=True).startswith("1|"))
        self.assertIn("[ ] Double Act",records.main_view(self.root))
        with self.log.open("a") as log:
            log.write(fight(6,3,2)+fight(7,3,3)+fight(8,3,4,1,alive=1))
        self.assertTrue(records.main_view(self.root,lobby=True).startswith("33|"))
        self.assertIn("[x] Double Act",records.main_view(self.root))
        self.assertEqual(records.main_view(self.root).count("[x]"),2)

    def test_finale_marks_come_only_from_complete_confirmed_runs(self):
        records.main_view(self.root, (self.room, "7-easy-12", "local"))
        def finish(run, offset, ending):
            return "".join(event(offset+n,run=run,fight=n,rules=f"0 0 0 0 0 0 {ending}").replace("v1","v4")
                           for n in range(1,8))
        self.log.write_text("".join(event(n) for n in range(1,8))+
                            finish(2,7,1)+finish(3,14,1)+
                            event(22,run=4,fight=7,rules="0 0 0 0 0 0 2").replace("v1","v4"))
        self.assertTrue(records.main_view(self.root,lobby=True).startswith("194|"))
        self.assertIn("Finales cleared   2/3   /   Elite, Encore",records.main_view(self.root))
        with self.log.open("a") as log:
            log.write(finish(5,22,2))
        self.assertTrue(records.main_view(self.root,lobby=True).startswith("450|"))
        self.assertIn("Finales cleared   3/3   /   Elite, Encore, Boss Duo",records.main_view(self.root))
        self.assertEqual(records.main_view(self.root).count("[x]"),1)

    def test_gallery_is_a_snapshot_of_confirmed_milestones(self):
        init = (self.room, "7-easy-12", "solo")
        self.assertEqual(records.main_view(self.root, init, lobby=True), "0|0|")
        self.log.write_text(event(1, bonus=1) * 2 + event(8, fight=7))
        self.assertEqual(records.main_view(self.root, init, lobby=True),
                         "1|0|1 win   /   0 clears   /   1 bonus Heart")
        with self.log.open("a") as log:
            for i in range(2, 8):
                log.write(event(i, hearts=0, sweep=int(i==7)))
        self.assertTrue(records.main_view(self.root, init, lobby=True).startswith("91|"))
        self.assertEqual(records.main_view(self.root).count("[x]"), 4)

    def test_earned_heart_is_visible_at_next_launch_even_if_rest_never_finishes(self):
        records.main_view(self.root, (self.room, "7-easy-12", "solo"), lobby=True)
        self.log.write_text(event(1, bonus=1) + "sanctuary: split ballot 2 hearts 3\n")
        second = self.root / "arena" / "play.relaunch"
        second.mkdir()
        profile = records.main_view(self.root, (second, "7-easy-22", "local"), lobby=True)
        self.assertEqual(profile, "1|0|1 win   /   0 clears   /   1 bonus Heart")
        self.assertEqual(records.main_view(self.root, lobby=True), profile)

    def test_only_registered_confirmed_games_count_once(self):
        self.assertEqual(records.main_view(self.root, (self.room, "7-easy-12", "solo")), "")
        self.log.write_text("coop: game 1 port 0 stocks 1 sync 1 percent 3\n"
                            "coop: interrupted\n" + event(1, bonus=1) * 2 + event(2)[:-1])
        (self.room / "1" / "output").write_text(event(1) + event(2))
        other = self.room.with_name("play.xxxxxx")
        (other / "0").mkdir(parents=True)
        (other / "0" / "output").write_text(event(1))
        summary = records.main_view(self.root)
        self.assertIn("1 win   /   0 clears   /   1 bonus Heart", summary)
        with self.log.open("a") as output:
            output.write("\n")
        copied = shutil.copytree(self.room, self.room.with_name("play.copied"))
        updated = records.main_view(self.root)
        self.assertIn("2 wins   /   0 clears   /   1 bonus Heart", updated)
        shutil.rmtree(copied)
        shutil.rmtree(self.room)
        self.assertEqual(records.main_view(self.root), updated)

    def test_continues_retries_teamwork_and_new_lobby_settings(self):
        records.main_view(self.root, (self.room, "7-easy-12", "local"))
        with self.log.open("w") as file:
            file.write(event(1, alive=0))
            for index in range(1, 8):
                file.write(event(index + 1, fight=index, alive=1 if index == 3 else 2,
                                 hearts=0, bonus=int(index == 4)))
            for index in range(1, 8):
                file.write(event(index + 8, seed=13, fight=index, run=2,
                                 rules="3 1 2 1", sweep=int(index == 7)))
        summary = records.main_view(self.root)
        self.assertIn("14 wins   /   2 clears   /   1 bonus Heart", summary)
        self.assertIn("2 Runs   /   15 attempts   /   13 wins together", summary)
        self.assertIn("Local co-op", summary)
        self.assertIn("Easy", summary)
        self.assertIn("Very Hard", summary)
        self.assertIn("Competitive stages, Progressive AI, Classic items", summary)
        self.assertIn("seed 13", summary)
        for badge in ("Clean Sweep", "Last Heart", "Comeback", "First clear", "Teamwork"):
            self.assertIn(f"[x] {badge}", summary)
        self.assertEqual(records.main_view(self.root, (self.room, "7-easy-12", "local")),
                         "14 wins   /   2 clears   /   1 bonus Heart")

    def test_themed_lineups_have_separate_bests_and_read_legacy_events(self):
        records.main_view(self.root, (self.room, "7-easy-12", "solo"))
        self.log.write_text(event(1) + event(2, run=2, fight=1, rules="0 0 0 0 1").replace("v1", "v2"))
        summary = records.main_view(self.root)
        self.assertIn("2 wins",summary)
        self.assertIn("Themed",summary)
        self.assertEqual(summary.count("1/7"),2)

    def test_trained_partner_gets_its_own_solo_best(self):
        records.main_view(self.root, (self.room, "7-easy-12", "solo"))
        self.log.write_text(
            event(1)+event(2,run=2,fight=1,rules="0 0 0 0 0 0 0 1").replace("v1","v5")+
            event(3,run=2,fight=2,rules="0 0 0 0 0 0 0").replace("v1","v4")+
            event(4,run=3,fight=1,rules="0 0 0 0 0 0 0 2").replace("v1","v5"))
        summary=records.main_view(self.root)
        self.assertEqual(summary.count("1/7"),2)
        self.assertEqual(summary.count("Solo + Pro"),1)
        self.assertEqual(summary.count("PARTNER=pro"),1)
        self.assertIn("2 wins",summary)
        other=self.room.with_name("play.couch")
        (other/"0").mkdir(parents=True)
        records.main_view(self.root,(other,"7-easy-12","local"))
        (other/"0/output").write_text(event(1,rules="0 0 0 0 0 0 0 1").replace("v1","v5"))
        self.assertEqual(records.main_view(self.root),summary)

    def test_special_fights_keep_separate_bests_and_replay_masks(self):
        settings = "7-easy-12-curated-competitive-scrambles-captains-classic-boss-classic-mixed"
        records.main_view(self.root, (self.room, settings, "solo"))
        self.log.write_text("".join(event(i, run=i, fight=1, rules=f"0 0 0 3 2 0 2 0 2 {mask}").replace("v1", "v6")
                                    for i, mask in enumerate((15, 11, 16), 1)))
        summary = records.main_view(self.root)
        self.assertEqual(summary.count("1/7"), 2)
        self.assertEqual(summary.count("ITEMS=scrambles"), 2)
        self.assertIn("SPECIAL=mixed:b", summary)
        self.assertIn("SPECIAL=mixed PARTNER=cpu\n", summary)

    def test_dynamic_variety_records_preserve_enrage(self):
        spec = "7-easy-12-variety-dynamic+-scrambles-captains-classic-boss-classic-mixed:1f"
        records.main_view(self.root, (self.room, spec, "solo"))
        self.log.write_text(event(1, rules="0 3 8 3 2 0 2 0 2 31").replace("v1", "v7"))
        summary = records.main_view(self.root)
        self.assertIn("STAGES=variety AI=dynamic+", summary)
        self.assertIn("SPECIAL=mixed:1f", summary)

    def test_chaos_and_seven_bit_records(self):
        spec = "7-easy-12-chaos-dynamic+-scrambles-captains-classic-boss-classic-mixed:7f"
        records.main_view(self.root, (self.room, spec, "solo"))
        self.log.write_text("".join(event(i, run=i, fight=1, rules=f"0 4 8 3 2 0 2 0 2 {mask}").replace("v1", "v7")
                                    for i, mask in enumerate((32, 64, 127, 128), 1)))
        summary = records.main_view(self.root)
        self.assertEqual(summary.count("STAGES=chaos AI=dynamic+"), 3)
        for mask in ("20", "40", "7f"):
            self.assertIn(f"SPECIAL=mixed:{mask}", summary)
        self.assertNotIn("SPECIAL=mixed:80", summary)

    def test_plus_rosters_are_separate_replayable_categories(self):
        records.main_view(self.root, (self.room,"7-easy-12-curated-pro+-off","solo"))
        self.log.write_text("".join(event(i,run=i,fight=1,rules=f"0 0 {i+2} 0 0 0 0").replace("v1","v4")
                                    for i in range(1,5)))
        summary=records.main_view(self.root)
        for style in ("pro","adaptive","pro+","adaptive+"):
            self.assertIn(f"AI={style} ITEMS=off",summary)
        self.assertEqual(summary.count("1/7"),4)

    def test_adaptive_and_fixed_pro_runs_have_distinct_commands(self):
        records.main_view(self.root, (self.room, "7-easy-12-curated-pro-off", "solo"))
        self.log.write_text(event(1,rules="0 0 3 0 0 0 0").replace("v1","v4")+
                            event(2,run=2,fight=1,rules="0 0 4 0 0 0 0 1").replace("v1","v5"))
        summary=records.main_view(self.root)
        self.assertEqual(summary.count("1/7"),2)
        self.assertIn("AI=pro ITEMS=off",summary)
        self.assertIn("AI=adaptive ITEMS=off",summary)
        self.assertIn("Adaptive AI",summary)
        self.assertIn("PARTNER=pro",summary)

    def test_trained_rivals_have_a_separate_best_and_replay_command(self):
        records.main_view(self.root, (self.room, "7-easy-12-curated-pro-off", "solo"))
        self.log.write_text(event(1)+event(2,run=2,fight=1,rules="0 0 3 0 0 0 0").replace("v1","v4"))
        summary=records.main_view(self.root)
        self.assertEqual(summary.count("1/7"),2)
        self.assertIn("Pro AI",summary)
        self.assertIn("make solo LENGTH=7 DIFFICULTY=easy SEED=12 STAGES=curated AI=pro ITEMS=off",summary)

    def test_captains_lineup_is_a_separate_classic_best_and_replays_as_full_run(self):
        settings = "7-easy-33811-curated-competitive-off-captains-classic-elite"
        records.main_view(self.root, (self.room, settings, "solo"))
        self.log.write_text(
            event(1, run=1, fight=1).replace("v1", "v4") +
            event(2, run=2, fight=1, rules="0 0 0 0 1 0 0").replace("v1", "v4") +
            event(3, run=3, fight=1, rules="0 0 0 0 2 0 0").replace("v1", "v4")
        )
        summary = records.main_view(self.root)
        self.assertIn("Captains", summary)
        self.assertIn("Themed", summary)
        commands = [line.strip() for line in summary.splitlines()
                    if line.strip().startswith("make ")]
        self.assertIn("make solo LENGTH=7 DIFFICULTY=easy SEED=12 STAGES=curated AI=competitive "
                      "ITEMS=off LINEUP=captains GOALS=classic FINALE=elite PARTNER=cpu", commands)
        self.assertFalse(any("FIGHT=" in command or "MODE=adventure" in command or
                             "MODE=roguelike" in command for command in commands))

    def test_teamwork_has_a_separate_best_and_disabled_goals_cannot_earn_hearts(self):
        records.main_view(self.root, (self.room, "7-easy-12", "solo"))
        self.log.write_text(event(1) +
                            event(2, run=2, fight=1, rules="0 0 0 0 0 1").replace("v1", "v3") +
                            event(3, run=3, fight=1, rules="0 0 0 0 0 2", bonus=1).replace("v1", "v3"))
        summary = records.main_view(self.root)
        self.assertIn("2 wins", summary)
        self.assertIn("Teamwork goals", summary)
        self.assertEqual(summary.count("1/7"), 2)

    def test_three_finales_have_separate_bests(self):
        records.main_view(self.root, (self.room, "7-easy-12", "solo"))
        self.log.write_text(event(1) +
                            event(2, run=2, fight=1, rules="0 0 0 0 0 0 1").replace("v1", "v4") +
                            event(3, run=3, fight=1, rules="0 0 0 0 0 0 2").replace("v1", "v4") +
                            event(4, run=4, fight=1, rules="0 0 0 0 0 0 3").replace("v1", "v4"))
        summary = records.main_view(self.root)
        self.assertIn("3 wins", summary)
        self.assertIn("Encore finale", summary)
        self.assertIn("Boss Duo finale", summary)
        self.assertEqual(summary.count("1/7"), 3)

    def test_invalid_events_cannot_award_badges_or_fabricate_victory(self):
        records.main_view(self.root, (self.room, "7-easy-12", "solo"))
        self.log.write_text(event(1, fight=7) + event(2, rules="0 0 9 0") +
                            event(3, alive=0, bonus=1) + event(4, sweep=1) +
                            event(5, alive=5) + event(6, fight=2))
        self.assertIn("Finish a campaign fight", records.main_view(self.root))

    def test_best_prefers_more_wins_then_fewer_continues(self):
        records.main_view(self.root, (self.room, "7-easy-12", "solo"))
        self.log.write_text(event(1, alive=0) + event(2, fight=1) + event(3, fight=2)
                            + event(4, run=2, fight=1, seed=13) + event(5, run=2, fight=2, seed=13)
                            + event(6, run=3, fight=1, seed=14))
        summary = records.main_view(self.root)
        self.assertIn("seed 13", summary)
        self.assertNotIn("seed 12", summary)
        self.assertIn("2/7", summary)
        self.assertIn("[ ] First clear", summary)
        self.assertNotIn("[x] Comeback", summary)

    def test_import_one_legacy_solo_clear_only_when_both_logs_agree(self):
        report = "".join(
            f"classic: seed 99 game {i} fight {i}/7 stage 28 pair 2 20 level 1 hearts 2\n"
            f"coop: game {i} port 0 stocks 1 sync 1 percent 40\n"
            f"coop: game {i} port 1 stocks 1 sync 1 percent 30\n"
            + ("challenge: game 1 Stand Together earned hearts 3 total 1\n" if i == 1 else "")
            + f"score: game {i} cpu outs {2*i} | 1 KO 20.00 dealt 40.00 taken\n"
            for i in range(1, 8))
        self.log.write_text("solo: P1 GC port 2, CPU level 7\n" + report + "coop: victory\n")
        second = self.room / "1" / "output"
        second.write_text(report)
        with self.assertRaises(ValueError):
            records.main_view(self.root, legacy=self.room)
        second.write_text(report.replace("percent 30", "percent 42") + "coop: victory\n")
        with self.assertRaises(ValueError):
            records.main_view(self.root, legacy=self.room)
        for mode in ("Adventure", "Roguelike"):
            with self.subTest(mode=mode):
                second.write_text(f"journey: {mode} seed 99\n" + report + "coop: victory\n")
                with self.assertRaisesRegex(ValueError, "pre-records"):
                    records.main_view(self.root, legacy=self.room)
        second.write_text(report + "coop: victory\n")
        imported = records.main_view(self.root, legacy=self.room)
        self.assertIn("7 wins   /   1 clear   /   1 bonus Heart", imported)
        duplicate = shutil.copytree(self.room, self.room.with_name("play.copied"))
        self.assertEqual(records.main_view(self.root, legacy=duplicate), imported)

    def test_reopening_reads_only_new_complete_lines(self):
        from unittest.mock import patch
        records.main_view(self.root, (self.room, "7-easy-12", "native"))
        self.log.write_text("diagnostics\n" + event(1) + event(2)[:-1])
        records.main_view(self.root)
        with self.log.open("a") as output:
            output.write("\n")
        starts = []
        read = records.read_events

        def track(output):
            starts.append(output.tell())
            yield from read(output)

        with patch.object(records, "read_events", track):
            summary = records.main_view(self.root)
        self.assertEqual(starts, [len("diagnostics\n" + event(1))])
        self.assertIn("2 wins", summary)
        self.assertIn("Rollback co-op", summary)

    def test_play_best_uses_actual_lobby_rules_and_the_winning_seed(self):
        records.main_view(self.root, (self.room, "7-easy-12", "native"))
        def edited(game, run, fight, seed):
            return event(game, run=run, fight=fight, seed=seed,
                         rules="3 2 2 2 1 3 2").replace("v1", "v4")
        self.log.write_text(event(1) + edited(2, 2, 1, 4294967295) +
                            edited(3, 2, 2, 4294967295) + edited(4, 3, 1, 0))
        commands = [line.strip() for line in records.main_view(self.root).splitlines()
                    if line.strip().startswith("make ")]
        self.assertEqual(commands, [
            "make native-classic LENGTH=7 DIFFICULTY=easy SEED=12 STAGES=curated AI=competitive "
            "ITEMS=off LINEUP=shuffle GOALS=classic FINALE=elite",
            "make native-classic LENGTH=7 DIFFICULTY=veryhard SEED=4294967295 STAGES=home "
            "AI=progressive ITEMS=curated LINEUP=themed GOALS=doubles FINALE=boss",
        ])
        self.assertNotIn("make ", records.main_view(self.root, lobby=True))

    def test_play_best_local_commands(self):
        records.main_view(self.root, (self.room, "7-easy-12", "solo"))
        self.log.write_text(event(1, seed=0))
        other = self.room.with_name("play.couch")
        (other / "0").mkdir(parents=True)
        records.main_view(self.root, (other, "7-easy-1", "local"))
        (other / "0" / "output").write_text(event(1, seed=1, rules="1 1 1 1 1 1 1").replace("v1", "v4"))
        summary = records.main_view(self.root)
        self.assertIn("make solo LENGTH=7 DIFFICULTY=easy SEED=0 ", summary)
        self.assertIn("make classic LENGTH=7 DIFFICULTY=normal SEED=1 STAGES=competitive "
                      "AI=vanilla ITEMS=classic LINEUP=themed GOALS=teamwork FINALE=encore", summary)
