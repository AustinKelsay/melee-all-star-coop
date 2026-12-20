"""Unit and real two-peer WebRTC integration tests for the GUI launcher."""
import asyncio
import base64
from datetime import date, timedelta
import hashlib
import zlib
from unittest.mock import AsyncMock, patch
import importlib.util
import json
import os
import shutil
import subprocess
from pathlib import Path
import tempfile
import threading
import unittest
import urllib.error
import urllib.request

from launcher.local_signal import LocalSignalServer, normalize_code
from launcher.modes import (
    DIFFICULTIES,
    LENGTHS,
    MODES,
    customized_fields,
    default_config,
    normalize_config,
    summarize,
    to_classic_spec,
)
from launcher.signal_client import SignalClient, SignalError
from native.invite import campaign_name, classic_settings, invite, parse, version

HAS_AIORTC = importlib.util.find_spec("aiortc") is not None


class LauncherUI(unittest.TestCase):
    def test_doubles_rule_catalog(self):
        from launcher.modes import catalog_payload
        catalog = catalog_payload()
        for key, labels, default in [
            ("boss_mode", ["Off", "Bosses Only", "All Eligible"], "bosses"),
            ("pro_speed", ["Standard", "Chill", "Fast"], "standard"),
        ]:
            self.assertEqual([item["label"] for item in catalog["options"][key]], labels)
            for mode in catalog["modes"]:
                expected = "all" if mode["id"] == "bossrush" and key == "boss_mode" else default
                self.assertEqual(mode["defaults"][key], expected)

    def test_controller_and_live_dom(self):
        from launcher.modes import catalog_payload
        from launcher.updater import APP_VERSION
        chrome = shutil.which("chromium") or shutil.which("google-chrome")
        if not chrome or not shutil.which("node"):
            self.skipTest("Node and Chromium required for launcher DOM checks")
        import records
        cfg = default_config()
        boss = default_config("bossrush")
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            room = root / "arena/play.ui"
            room.mkdir(parents=True)
            records.register(root, room, "7-hard-12", "local")
            (room / "campaign.log").write_text("".join(
                f"record: v12 {i} 1 12 {i} 7 2 0 3 {int(i == 7)} 0 2 0 0 0 2 0 2 0 0 15 "
                f"{'2 9' if i == 7 else '-1 -1'} 0 2 0 16777215 0 0 1 2 150 65 0 1 80 25 0 2 9\n"
                for i in range(1, 8)))
            career = records.career_summary(root)
            for fmt in (1, 2):
                line = (f"record: v13 1 1 12 1 7 1 1 3 0 0 2 0 0 0 2 0 2 0 0 15 -1 -1 "
                        f"0 2 0 1052672 0 0 1 2 150 65 0 0 0 0 0 2 -1 {fmt}")
                career["recentRuns"].append(records._recent_run("solo", [records.parse_record(line.encode())]))
        state = dict(view="home", playKind="solo", config=cfg, summary=summarize(cfg, play_kind="solo"),
                     career=career, boss=dict(config=boss, summary=summarize(boss)),
                     formats={key: summarize(dict(cfg, partner_mode=partner, solo_scaling=scaling))
                              for key, partner, scaling in (("cpu", "cpu", "1v1"), ("pro", "pro", "1v1"),
                                                            ("1v1", "none", "1v1"), ("outnumbered", "none", "outnumbered"))},
                     env=dict(platform="linux", disc=dict(ok=True)), prefs={}, lastChanged=[],
                     update=dict(current=APP_VERSION, status="Add a release URL to check for updates"),
                     mutualModels=1, catalog=catalog_payload(1))
        subprocess.run(["node", Path(__file__).with_name("launcher_ui.cjs"), chrome],
                       input=json.dumps(state), text=True, check=True, timeout=20)


class EnvironmentChecks(unittest.TestCase):
    def setUp(self):
        from launcher import config
        self.disc = Path(self.enterContext(tempfile.TemporaryDirectory())) / "disc.iso"
        self.disc.write_bytes(b"clean")
        self.cache = self.disc.with_name("verify-cache.json")
        self.expected = hashlib.sha256(b"clean").hexdigest()
        self.enterContext(patch.multiple(config, VERIFY_CACHE=self.cache, DISC=self.expected))

    def test_disc_cache_requires_matching_digest_size_and_mtime(self):
        from arena_friend import verify
        from launcher import config

        self.assertTrue(config.check_disc(str(self.disc))["ok"])
        with patch("arena_friend.hashlib.sha256", side_effect=AssertionError("rehashed")):
            self.assertTrue(config.check_disc(str(self.disc))["ok"])
        with self.assertRaisesRegex(ValueError, "reference"):
            verify(self.disc, "different", "Disc", cache=self.cache)

        stamp = self.disc.stat().st_mtime_ns
        self.disc.write_bytes(b"longer")
        os.utime(self.disc, ns=(stamp, stamp))
        self.assertFalse(config.check_disc(str(self.disc))["ok"])
        self.disc.write_bytes(b"dirty")
        os.utime(self.disc, ns=(stamp, stamp + 2_000_000_000))
        self.assertFalse(config.check_disc(str(self.disc))["ok"])
        # Even an exact metadata match must never satisfy a strict check.
        os.utime(self.disc, ns=(stamp, stamp))
        with self.assertRaisesRegex(ValueError, "reference"):
            verify(self.disc, self.expected, "Disc")

    def test_cache_is_bounded_and_specific_to_the_resolved_path(self):
        from launcher import config

        self.enterContext(patch("arena_friend._CACHE_LIMIT", 2))
        stamp = self.disc.stat().st_mtime_ns
        self.assertTrue(config.check_disc(str(self.disc))["ok"])
        for name in ("second.iso", "third.iso"):
            other = self.disc.with_name(name)
            other.write_bytes(b"dirty")
            os.utime(other, ns=(stamp, stamp))
            self.assertFalse(config.check_disc(str(other))["ok"])
            other.write_bytes(b"clean")
            self.assertTrue(config.check_disc(str(other))["ok"])
        entries = json.loads(self.cache.read_bytes())
        self.assertEqual(len(entries), 2)
        self.assertNotIn(str(self.disc.resolve()), entries)

    def test_damaged_or_unwritable_cache_is_optional(self):
        from launcher import config

        for invalid in (b"{", b"[]", b"\xff"):
            self.cache.write_bytes(invalid)
            self.assertTrue(config.check_disc(str(self.disc))["ok"])
            entry = json.loads(self.cache.read_bytes())[str(self.disc.resolve())]
            self.assertEqual(entry, dict(size=5, mtime_ns=self.disc.stat().st_mtime_ns,
                                         sha256=self.expected))
        self.cache.unlink()
        with patch.object(Path, "replace", side_effect=PermissionError):
            self.assertTrue(config.check_disc(str(self.disc))["ok"])
        self.assertEqual(list(self.disc.parent.iterdir()), [self.disc])


class Preferences(unittest.TestCase):
    def test_solo_defaults_and_legacy_prefs(self):
        from launcher.config import load_prefs, save_prefs
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp)/"prefs.json"
            cfg = load_prefs(path)["config"]
            self.assertEqual((cfg["partner_mode"], cfg["solo_scaling"], cfg["partner_level"]), ("none", "1v1", 7))
            for raw, fav_mode, fav_level in (("pro", "pro", "pro"), ("9", "cpu", 9), ([], "none", 7)):
                legacy = {"partner_level": raw, "partner": 2, "seed": "42"}
                path.write_text(json.dumps(dict(config=legacy, volume=61, favorites=[dict(config=legacy)])))
                prefs = load_prefs(path)
                self.assertEqual(json.loads(path.read_text())["config"], legacy)
                cfg = prefs["config"]
                # Upgrading a pre-v4.1 active config defaults Solo Run to True Solo,
                # while explicitly saved pre-v4.1 favorites keep their inferred AI partner.
                self.assertEqual((cfg["partner_mode"], cfg["solo_scaling"], cfg["partner"]), ("none", "1v1", 2))
                fav = prefs["favorites"][0]["config"]
                self.assertEqual((fav["partner_mode"], fav["partner_level"], fav["partner"]), (fav_mode, fav_level, 2))
                self.assertEqual(save_prefs(prefs, path), prefs)
                self.assertEqual(prefs["volume"], 61)
            # Explicit partner_mode persists across reloads.
            explicit = dict(prefs["config"], partner_mode="pro", partner_level="pro")
            save_prefs(dict(prefs, config=explicit), path)
            self.assertEqual(load_prefs(path)["config"]["partner_mode"], "pro")

    def test_solo_specs_and_run_codes(self):
        from launcher.modes import encode_run_code, decode_run_code
        from native.invite import local_settings
        for mode in MODES:
            for scaling in ("1v1", "outnumbered"):
                cfg = dict(default_config(mode), seed="123", solo_scaling=scaling)
                legacy = to_classic_spec(cfg)
                for kind in ("host", "join", "couch"):
                    self.assertEqual(to_classic_spec(cfg, play_kind=kind), legacy)
                    self.assertFalse(encode_run_code(cfg, play_kind=kind).startswith("LHRUN.4."))
                self.assertEqual(to_classic_spec(cfg, play_kind="solo"), local_settings(legacy, "none", scaling))
                code = encode_run_code(cfg)
                self.assertTrue(code.startswith("LHRUN.4."))
                self.assertEqual(decode_run_code(code), cfg)
                with self.assertRaises(ValueError):
                    decode_run_code(code.replace(".4.", ".3."))
                for partner in ("cpu", "pro"):
                    paired = dict(cfg, partner_mode=partner)
                    self.assertEqual(to_classic_spec(paired, play_kind="solo"), legacy)
                    self.assertEqual(decode_run_code(encode_run_code(paired))["partner_mode"], partner)
                summary = summarize(cfg, play_kind="solo")
                self.assertIn("True Solo", summary["headline"])
                self.assertIn("Pure 1v1" if scaling == "1v1" else "1v1 → 1v2 → 1v3", " ".join(summary["bullets"]))
                if mode == "roguelike":
                    for phrase in ("21 solo upgrades", "4 Cursed Relics", "9 synergies"):
                        self.assertIn(phrase, " ".join(summary["bullets"]))

    def test_favorites_keep_slots_and_sanitize_names_and_configs(self):
        from launcher.config import load_prefs, save_prefs
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "prefs.json"
            raw = {"favorites": [None, {"name": "  My\n  Rules ", "config": {"length": 9, "seed": "04"}},
                                 {"name": [], "config": {"mode": [], "seed": "²"}}, {"config": {}}]}
            path.write_text(json.dumps(raw))
            for prefs in (load_prefs(path), save_prefs(raw, path), load_prefs(path)):
                slots = prefs["favorites"]
                self.assertEqual(len(slots), 3)
                self.assertFalse(slots[0])
                self.assertEqual(slots[1], {"name": "My Rules", "config": dict(default_config(), seed="4")})
                self.assertEqual(slots[2], {"name": "All-Star · 13 · Normal", "config": default_config()})
            for invalid in ("bad", {}, [42, {"config": False}]):
                self.assertEqual(save_prefs({"favorites": invalid}, path)["favorites"], [])

    def test_volume_round_trip_and_repair(self):
        from launcher.config import load_prefs, save_prefs
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "prefs.json"
            self.assertEqual(load_prefs(path)["volume"], 35)
            for value, expected in ((-10, 0), (0, 0), ("73", 73), (150, 100), (None, 35),
                                    (True, 35), ([], 35), ("loud", 35)):
                path.write_text(json.dumps({"volume": value}))
                self.assertEqual(load_prefs(path)["volume"], expected)
                self.assertEqual(save_prefs({"volume": value}, path)["volume"], expected)
                self.assertEqual(json.loads(path.read_text())["volume"], expected)


class ModePresetsTests(unittest.TestCase):
    def test_fun_night_presets_save_all_choices_but_launch_only_eligible_twists(self):
        from launcher.modes import PRESETS, TWISTS, encode_run_code, decode_run_code
        party = PRESETS["launch_party"]()
        self.assertEqual(party, dict(default_config(length=7), friendly_fire=False, launch="party",
                                     stages="chaos", items="curated", special="frequent", lineup="themed"))
        self.assertEqual(party["twists"], list(TWISTS))
        ironman = PRESETS["ironman_pro"]()
        self.assertEqual(ironman, dict(default_config("doubles", length=25, difficulty="hard"),
                                       rivals="pro", lineup="captains", finale="boss"))
        for cfg in (party, ironman):
            self.assertEqual(normalize_config(cfg), cfg)
            self.assertEqual(decode_run_code(encode_run_code(cfg, resolve_seed=False)), cfg)
        self.assertEqual(to_classic_spec(dict(party, seed="0")),
                         "7-normal-0-chaos-dynamic-curated-themed-classic-boss-classic-frequent:6f-ff0:kb150")
        self.assertEqual(to_classic_spec(dict(ironman, seed="42"), mutual_models=2),
                         "25-hard-42-competitive-pro+-off-captains-doubles-boss")

    def test_boss_rush_defaults_and_mutual_models(self):
        from launcher.modes import boss_rush, decode_run_code, encode_run_code
        cfg = boss_rush()
        self.assertEqual(cfg, normalize_config({"mode": "bossrush"}))
        self.assertEqual((cfg["mode"], cfg["length"], cfg["seed"]), ("bossrush", 7, "random"))
        self.assertIn("every third fight", " ".join(summarize(cfg, play_kind="couch")["bullets"]))
        rogue = " ".join(summarize(default_config("roguelike"), play_kind="couch")["bullets"])
        for text in ("24 upgrades", "9 synergies", "Cursed Altars"):
            self.assertIn(text, rogue)
        for length in LENGTHS:
            cfg = dict(default_config("bossrush", length=length), seed="42")
            self.assertEqual(decode_run_code(encode_run_code(cfg)), cfg)
            for models, ai in ((2, "dynamic+"), (1, "dynamic"), (0, "competitive")):
                self.assertEqual(to_classic_spec(cfg, mutual_models=models),
                                 f"{length}-normal-42-competitive-{ai}-off-captains-classic-boss-bossrush-off-std-all-standard")
        self.assertTrue(to_classic_spec(dict(cfg, boss_mode="bosses")).endswith("-bossrush"))
        self.assertEqual(decode_run_code("LHRUN.3.AAEBAwIBAgECAgEAFAAAAQACAH8AAAAAe945f_Q"),
                         dict(default_config(), seed="123", boss_mode="all", partner_mode="pro", partner_level="pro"))

    def test_ai_run_code_versions(self):
        from launcher.modes import encode_run_code, decode_run_code
        for ff, old in ((True, "LHRUN.1.AAEBAwIBAgECAgEAFAAAfwAAAAB717wCjw"),
                        (False, "LHRUN.2.AAEBAwIBAgECAgEAFAAAAAB_AAAAAHsDuzPG")):
            for mode in ("off", "bosses", "all"):
                for speed in ("standard", "fast", "chill"):
                    cfg = dict(default_config(), seed="123", friendly_fire=ff, boss_mode=mode, pro_speed=speed,
                               partner_mode="pro", partner_level="pro")
                    code = encode_run_code(cfg)
                    if (mode, speed) == ("bosses", "standard"):
                        self.assertEqual(code, old)
                    else:
                        self.assertTrue(code.startswith("LHRUN.3."))
                        self.assertTrue(to_classic_spec(cfg).endswith(f"-{mode}-{speed}"))
                    self.assertEqual(decode_run_code(code), cfg)

    def test_run_code_roundtrip_and_seed(self):
        from launcher.modes import decode_run_code, encode_run_code
        for mode in MODES:
            for seed in ("0", "4294967295", "random"):
                cfg = default_config(mode, length=25, difficulty="veryhard")
                cfg.update(seed=seed, stages="home", rivals="adaptive", items="classic", lineup="themed",
                           goals="teamwork", finale="encore", special="frequent", twists=["metal", "hyper"],
                           walk=False, roster="grid", partner=0, partner_mode="cpu", partner_level=9, practice_fight=25)
                cfg.update(boss_mode="bosses")
                if mode == "bossrush":
                    cfg.update(lineup="captains", finale="boss")
                code = encode_run_code(cfg, resolve_seed=False)
                self.assertRegex(code, r"^LHRUN\.1\.[a-zA-Z0-9_-]+$")
                self.assertEqual(decode_run_code("  " + code + "\n"), cfg)
                with patch("launcher.modes.secrets.randbits", return_value=42):
                    resolved = decode_run_code(encode_run_code(cfg))
                    self.assertEqual(resolved, dict(cfg, seed="42" if seed == "random" else seed))
                    self.assertEqual(cfg["seed"], seed)

    def test_gameplay_switches_in_specs_summaries_and_run_codes(self):
        from launcher.modes import decode_run_code, encode_run_code
        for mode in MODES:
            original = dict(default_config(mode), seed="42", partner_mode="cpu")
            self.assertIs(original["friendly_fire"], True)
            self.assertEqual(original["launch"], "standard")
            self.assertFalse(summarize(original)["edited"])
            self.assertEqual(decode_run_code(encode_run_code(original)), original)
            for fire, launch, token in ((False, "standard", "ff0"), (True, "spicy", "kb125"),
                                        (True, "party", "kb150"), (False, "spicy", "ff0:kb125"),
                                        (False, "party", "ff0:kb150")):
                cfg = dict(original, friendly_fire=fire, launch=launch, boss_mode="bosses")
                code = encode_run_code(cfg)
                self.assertTrue(code.startswith("LHRUN.2."))
                self.assertEqual(decode_run_code(code), cfg)
                with self.assertRaises(ValueError):
                    decode_run_code(code.replace(".2.", ".1."))
                for models in (0, 1, 2):
                    spec = to_classic_spec(cfg, mutual_models=models)
                    special = ("mixed:7f" if models else "mixed:6f") if mode == "allstar" else "off"
                    self.assertEqual(spec.split("-")[9:], [MODES[mode]["campaign"], special, token])
                    self.assertEqual(classic_settings(spec), spec)
                summary = summarize(cfg)
                self.assertTrue(summary["career"])
                self.assertEqual(summary["practice"], mode in ("allstar", "doubles"))
                self.assertIn("Team Attack " + ("On" if fire else "Off"), " ".join(summary["bullets"]))
                self.assertIn("Launch Ratio", " ".join(summary["bullets"]))
                self.assertEqual("Team Attack Off" in summary["editedChips"], not fire)
                self.assertEqual(len(summary["editedChips"]), int(not fire) + int(launch != "standard") + int(mode == "bossrush"))
        self.assertTrue(to_classic_spec(dict(cfg, twists=[], special="mixed")).endswith("-off-ff0:kb150"))
        self.assertEqual(normalize_config({"friendly_fire": "false", "launch": "invalid"}), default_config())
        # Version 2 adds two choices immediately before the mask and seed.
        data = bytearray(base64.urlsafe_b64decode(code.split(".")[2] + "==")[:-4])
        for pair in ((1, 0), (2, 1), (0, 3)):
            data[-8:-6] = bytes(pair)
            raw = data + zlib.crc32(data).to_bytes(4, "big")
            with self.assertRaises(ValueError):
                decode_run_code("LHRUN.2." + base64.urlsafe_b64encode(raw).decode().rstrip("="))

    def test_run_code_rejects_damaged_unknown_and_noncanonical_settings(self):
        from launcher.modes import decode_run_code, encode_run_code
        code = encode_run_code(dict(default_config(), seed="123"), play_kind="couch")
        self.assertEqual(code, "LHRUN.1.AAEBAwIBAgECAgEAFAAAfwAAAAB717wCjw")
        for bad in (None, 123, "", "LHJOIN.1.foo", code.replace(".1.", ".2."), code + "=",
                    code[:-1], code[:-2] + "!!", code + "A"*10000, code[:10] + "Z" + code[11:]):
            with self.subTest(bad=str(bad)[:50]), self.assertRaisesRegex(ValueError, "Run Code"):
                decode_run_code(bad)
        # Recompute the checksum so the field validation itself has to reject these.
        raw = bytearray(base64.urlsafe_b64decode(code.split(".")[2] + "==")[:-4])
        for i in range(len(raw)-4):
            data = raw.copy()
            data[i] = 255
            payload = data + zlib.crc32(data).to_bytes(4, "big")
            with self.subTest(index=i), self.assertRaises(ValueError):
                decode_run_code("LHRUN.1." + base64.urlsafe_b64encode(payload).decode().rstrip("="))

    def test_daily_rotation_across_year_and_stable_seed(self):
        from launcher.modes import daily_challenge
        days = [date(2026, 12, 30) + timedelta(days=i) for i in range(5)]
        rotation = []
        for day in days:
            daily = daily_challenge(day)
            self.assertEqual(daily, daily_challenge(day))
            self.assertIn(day.isoformat(), daily["title"])
            cfg = daily["config"]
            self.assertEqual(cfg, normalize_config(cfg))
            self.assertEqual(cfg["seed"], str(int(hashlib.sha256(day.isoformat().encode()).hexdigest()[:8], 16)))
            self.assertIn(cfg["seed"], to_classic_spec(cfg))
            rotation.append((cfg["mode"], cfg["length"], cfg["special"]))
            if cfg["length"] == 7:
                self.assertEqual(cfg["twists"], ["blitz", "hyper"])
            elif cfg["mode"] == "allstar":
                self.assertEqual(cfg["stages"], "chaos")
            elif cfg["mode"] == "adventure":
                self.assertEqual(cfg["finale"], "boss")
        self.assertEqual(rotation[0], rotation[-1])
        self.assertCountEqual(rotation[:4], [("allstar", 13, "mixed"), ("roguelike", 13, "frequent"),
                                             ("allstar", 7, "frequent"), ("adventure", 13, "off")])

    def test_partner_catalog_matches_game_menu_ids(self):
        import re
        from launcher.modes import catalog_payload
        header = (Path(__file__).resolve().parents[1] / "src/roster.hpp").read_text()
        names = re.findall(r'"([^"]+)"', header)
        for models, trained in ((0, []), (1, [2, 9, 17, 20]), (2, [0, 2, 7, 9, 17, 19, 20])):
            partners = catalog_payload(models)["partners"]
            self.assertEqual([p["label"] for p in partners], names)
            self.assertEqual([p["id"] for p in partners if p["pro"]], trained)

    def test_roster_default_and_saved_fallback(self):
        for mode in MODES:
            self.assertEqual(default_config(mode)["roster"], "doubles")
            self.assertEqual(normalize_config({"mode": mode})["roster"], "doubles")
        self.assertEqual(normalize_config({"roster": "grid"})["roster"], "grid")

    def test_all_modes_produce_valid_canonical_specs(self):
        for mode_id in MODES:
            for length in LENGTHS:
                for diff in DIFFICULTIES:
                    for models in (0, 1, 2):
                        cfg = default_config(mode_id, length=length, difficulty=diff)
                        spec = to_classic_spec(cfg, mutual_models=models, resolve_seed=True)
                        # Must round-trip through native.invite.classic_settings cleanly.
                        self.assertEqual(classic_settings(spec), spec)
                        parts = spec.split("-")
                        self.assertEqual(int(parts[0]), length)
                        self.assertEqual(parts[1], diff)
                        if mode_id in ("adventure", "roguelike"):
                            self.assertEqual(parts[-1], mode_id)
                        elif mode_id == "bossrush":
                            self.assertEqual(parts[9:], ["bossrush", "off", "std", "all", "standard"])
                        elif mode_id == "allstar":
                            self.assertEqual(parts[5:], ["scrambles", "captains", "classic", "boss", "classic", "mixed:7f" if models else "mixed:6f"])
                        else:
                            self.assertEqual(len(parts), 9)

    def test_encounter_checklist_and_invites(self):
        cfg = default_config()
        self.assertEqual(cfg["twists"], ["giant", "metal", "tiny_swarm", "item_scramble", "enrage", "blitz", "hyper"])
        self.assertEqual(summarize(cfg)["specialCount"], 5)  # Enrage may land on a Captain.
        self.assertEqual(summarize(cfg, mutual_models=0)["specialCount"], 4)
        cfg.update(seed="42", lineup="shuffle", twists=["item_scramble", "metal", "giant", "metal"])
        self.assertEqual(summarize(cfg)["specialCount"], 5)
        self.assertIn("5 surprise fights", " ".join(summarize(cfg)["bullets"]))
        spec = to_classic_spec(cfg)
        self.assertEqual(spec, "13-normal-42-variety-dynamic-scrambles-shuffle-classic-boss-classic-mixed:b")
        sdp = "v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n"
        for mode in ("classic", "adventure", "roguelike"):
            custom = spec.replace("-classic-mixed", f"-{mode}-mixed")
            self.assertEqual(campaign_name(custom), mode.title())
            code = invite(sdp, "build", False, False, False, custom)
            self.assertEqual(parse(code, "build", False)[3], custom)
        for token in ("off", "mixed:0", "mixed:80", "mixed:01", "mixed:1F", "mixed:", "mixed:z", "mixed:7-extra", "mixed:7:2"):
            with self.assertRaises(ValueError):
                classic_settings(spec.replace("mixed:b", token))
        cfg.update(items="off")
        self.assertEqual(normalize_config(cfg)["twists"], ["giant", "metal"])
        self.assertTrue(to_classic_spec(cfg).endswith("-classic-mixed:3"))
        cfg.update(twists=["item_scramble"])
        self.assertEqual(summarize(cfg)["specialCount"], 0)
        self.assertEqual(len(to_classic_spec(cfg).split("-")), 9)
        doubles = default_config("doubles")
        self.assertEqual([doubles[k] for k in ("special", "items", "stages", "finale")],
                         ["off", "off", "competitive", "elite"])
        self.assertFalse(customized_fields(doubles))

    def test_mutual_model_auto_upgrade_and_fallback(self):
        cfg = default_config("allstar")
        self.assertIn("-dynamic+-", to_classic_spec(cfg, mutual_models=2))
        self.assertIn("-dynamic-", to_classic_spec(cfg, mutual_models=1))
        self.assertIn("-competitive-", to_classic_spec(cfg, mutual_models=0))
        cfg["rivals"] = "adaptive"
        self.assertIn("-adaptive+-", to_classic_spec(cfg, mutual_models=2))
        self.assertIn("-adaptive-", to_classic_spec(cfg, mutual_models=1))
        self.assertIn("-competitive-", to_classic_spec(cfg, mutual_models=0))

        cfg["rivals"] = "pro"
        self.assertIn("-pro+-", to_classic_spec(cfg, mutual_models=2))
        self.assertIn("-pro-", to_classic_spec(cfg, mutual_models=1))
        self.assertIn("-competitive-", to_classic_spec(cfg, mutual_models=0))

    def test_enrage_requires_mutual_rival_policies(self):
        from native import pro_ai
        cfg = default_config()
        cfg.update(seed="42", twists=["enrage"])
        for style in ("adaptive", "dynamic", "pro", "original", "competitive"):
            cfg["rivals"] = style
            for models in (0, 1, 2):
                enabled = models > 0 and style in ("adaptive", "dynamic", "pro")
                spec = to_classic_spec(cfg, mutual_models=models)
                self.assertEqual(pro_ai.selected(spec), enabled)
                self.assertEqual(pro_ai.expanded(spec), enabled and models == 2)
                self.assertEqual(spec.endswith("-classic-mixed:10"), enabled)
                summary = summarize(cfg, mutual_models=models)
                self.assertEqual(summary["enrageAvailable"], enabled)
                self.assertEqual(bool(summary["specialCount"]), enabled)
                self.assertEqual("Enrage" in " ".join(summary["bullets"]), enabled)
        cfg.update(items="off", rivals="dynamic", twists=["giant", "enrage", "item_scramble"])
        self.assertTrue(to_classic_spec(cfg).endswith("-mixed:11"))
        self.assertTrue(to_classic_spec(cfg, mutual_models=0).endswith("-mixed:1"))

    def test_chaos_uses_cpus_until_the_finale(self):
        cfg = default_config()
        cfg.update(seed="42", stages="chaos", twists=["enrage", "blitz", "hyper"])
        summary = summarize(cfg)
        self.assertFalse(summary["enrageAvailable"])
        self.assertIn("Classic Chaos", summary["editedChips"])
        self.assertIn("until Final Destination", " ".join(summary["bullets"]))
        for models in (0, 1, 2):
            spec = to_classic_spec(cfg, mutual_models=models)
            self.assertIn("-chaos-", spec)
            self.assertTrue(spec.endswith("-classic-mixed:60"))
        cfg.update(twists=["enrage"])
        self.assertEqual(summarize(cfg)["specialCount"], 0)
        cfg.update(stages="variety", twists=["giant", "metal", "tiny_swarm", "item_scramble", "enrage"])
        self.assertTrue(to_classic_spec(cfg).endswith("-classic-mixed:1f"))
        self.assertTrue(to_classic_spec(cfg, mutual_models=0).endswith("-classic-mixed"))

    def test_seven_bit_invite_masks(self):
        sdp = "v=0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n"
        for style in ("dynamic", "dynamic+"):
            base = f"7-hard-25-variety-{style}-scrambles-captains-classic-boss-classic-mixed"
            for mask in range(1, 128):
                spec = base + f":{mask:x}"
                canonical = base if mask == 15 else spec
                self.assertEqual(classic_settings(spec), canonical)
                code = invite(sdp, "build", False, False, False, spec, walk=True)
                self.assertEqual(parse(code, "build", False)[3], canonical)

    def test_edited_badge_and_fog_of_war_scaling(self):
        cfg = default_config("allstar", length=7, difficulty="hard")
        self.assertEqual(customized_fields(cfg), [])
        s7 = summarize(cfg, mutual_models=1)
        self.assertFalse(s7["edited"])
        self.assertEqual(s7["fogAhead"], 1)
        self.assertEqual(s7["hearts"], 2)

        cfg["items"] = "off"
        cfg["length"] = 25
        s25 = summarize(cfg, mutual_models=2)
        self.assertTrue(s25["edited"])
        self.assertIn("✎", s25["headline"])
        self.assertEqual(s25["editedChips"], ["Off"])
        self.assertEqual(s25["fogAhead"], 3)
        self.assertEqual(s25["hearts"], 5)
        self.assertIn("7 neural-net PRO fighters", s25["bullets"][1])


class SignalingContractTests(unittest.TestCase):
    def setUp(self):
        self.srv = LocalSignalServer("127.0.0.1", 0).start()
        self.client = SignalClient(self.srv.url)
        self.build = version()

    def tearDown(self):
        self.srv.stop()

    def test_code_normalization(self):
        self.assertEqual(normalize_code("heart-ab23"), "AB23")
        self.assertEqual(normalize_code(" ab23 "), "AB23")
        self.assertIsNone(normalize_code("HEART-O01I"))  # ambiguous chars excluded
        self.assertIsNone(normalize_code("TOO-LONG"))

    def test_full_signaling_lifecycle_and_validation(self):
        async def run():
            health = await self.client.health()
            self.assertTrue(health["ok"])

            room = await self.client.create_room(self.build, lan=True)
            code = room["code"]
            host_tok = room["hostToken"]
            self.assertTrue(room["displayCode"].startswith("HEART-"))

            # Build mismatch rejected
            with self.assertRaisesRegex(SignalError, "builds differ"):
                await self.client.join_room(code, "0" * 24)

            # Host cannot send offer before guest joins
            valid_sdp = "v=0\r\no=- 1 1 IN IP4 127.0.0.1\r\ns=-\r\nt=0 0\r\nm=application 9 UDP/DTLS/SCTP webrtc-datachannel\r\n"
            with self.assertRaisesRegex(SignalError, "Wait for guest"):
                await self.client.send_signal(code, host_tok, "offer", valid_sdp)

            # Guest joins
            joined = await self.client.join_room(room["displayCode"].lower(), self.build)
            guest_tok = joined["guestToken"]
            self.assertTrue(joined["lan"])

            # Third player rejected
            with self.assertRaisesRegex(SignalError, "already has two players"):
                await self.client.join_room(code, self.build)

            # Unauthorized read rejected
            with self.assertRaisesRegex(SignalError, "Unauthorized"):
                await self.client.get_room(code, "wrongtoken")

            # Reject media SDP with audio/video
            bad_sdp = "v=0\r\nm=audio 9 RTP/SAVPF 0\r\n"
            with self.assertRaisesRegex(SignalError, "data-only"):
                await self.client.send_signal(code, host_tok, "offer", bad_sdp)

            # Valid offer + answer exchange
            await self.client.send_signal(code, host_tok, "offer", valid_sdp)
            guest_view = await self.client.get_room(code, guest_tok)
            self.assertEqual(guest_view["offer"], valid_sdp)

            await self.client.send_signal(code, guest_tok, "answer", valid_sdp)
            host_view = await self.client.get_room(code, host_tok)
            self.assertEqual(host_view["answer"], valid_sdp)

            # Cleanup delete removes room
            await self.client.delete_room(code, host_tok)
            with self.assertRaisesRegex(SignalError, "not found"):
                await self.client.get_room(code, host_tok)

        asyncio.run(run())

    def test_signal_client_security_guards(self):
        with self.assertRaisesRegex(SignalError, "https://"):
            SignalClient("http://signal.example.com")
        # Remote HTTPS and loopback HTTP are accepted.
        self.assertEqual(SignalClient("https://signal.example.com/").base, "https://signal.example.com")
        self.assertEqual(SignalClient("http://127.0.0.1:9000/").base, "http://127.0.0.1:9000")

        async def run():
            for bad_code in ("../../etc", "AB23?x=1", "HEART-AB23/extra", "TOOLONG", ""):
                with self.assertRaisesRegex(SignalError, "4 letters or numbers"):
                    await self.client.join_room(bad_code, self.build)

        asyncio.run(run())

        from launcher.signal_client import _SignalRedirects
        import urllib.request
        handler = _SignalRedirects(allow_loopback=False)
        req = urllib.request.Request("https://signal.example.com/api/rooms")
        with self.assertRaisesRegex(SignalError, "https://"):
            handler.redirect_request(req, None, 302, "Found", {}, "http://signal.example.com/api/rooms")
        with self.assertRaisesRegex(SignalError, "https://"):
            handler.redirect_request(req, None, 302, "Found", {}, "http://127.0.0.1:8080/api/rooms")


@unittest.skipUnless(HAS_AIORTC, "requires the remote environment")
class PlusInstaller(unittest.IsolatedAsyncioTestCase):
    async def asyncSetUp(self):
        from launcher.server import LauncherServer
        from launcher.session import LauncherController
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.check = self.enterContext(patch("launcher.session.check_environment", return_value={"models": 1}))
        self.enterContext(patch("urllib.request.urlopen", side_effect=AssertionError("Unexpected download")))
        self.ctrl = LauncherController(prefs_path=Path(self.tmp.name) / "prefs.json")
        self.server = await LauncherServer(self.ctrl).start()
        self.addAsyncCleanup(self.server.stop)

    async def request(self, line, token=True):
        reader, writer = await asyncio.open_connection(self.server.host, self.server.port)
        self.addCleanup(writer.close)
        auth = f"X-Launcher-Token: {self.server.token}\r\n" if token else ""
        writer.write((f"{line} HTTP/1.1\r\nHost: {self.server.host}:{self.server.port}\r\n{auth}\r\n").encode())
        header = await reader.readuntil(b"\r\n\r\n")
        return int(header.split()[1]), reader

    async def post(self, expected=200, token=True):
        status, reader = await self.request("POST /api/install-plus", token)
        body = json.loads(await reader.read())
        self.assertEqual(status, expected, body)
        return body

    async def test_update_endpoints_and_invalidation(self):
        from launcher.updater import APP_VERSION, Release
        async def action(path, expected=200):
            status, reader = await self.request("POST /api/"+path)
            data = json.loads(await reader.read())
            self.assertEqual(status, expected, data)
            await asyncio.gather(*self.ctrl._bg_tasks)
            return self.ctrl.snapshot()["update"]

        await self.ctrl.update_prefs({"update_url": ""})
        idle = await action("check-update")
        self.assertEqual(idle["current"], APP_VERSION)
        self.assertIn("Add a release URL", idle["status"])
        self.assertFalse(idle["error"])
        await action("apply-update", 400)
        await self.ctrl.update_prefs({"update_url": "https://example.invalid/release"})
        with patch("launcher.updater.check", side_effect=ValueError("Offline")):
            self.assertEqual((await action("check-update"))["error"], "Offline")
        release = Release("4.2.0", "New routes", "https://example.invalid/kit.zip", "a"*64)
        with patch("launcher.updater.check", return_value=release), patch("launcher.updater.apply") as apply:
            self.assertTrue((await action("check-update"))["available"])
            await self.ctrl.update_prefs({"update_url": "https://example.invalid/new"})
            await action("apply-update", 400)
            await action("check-update")
            self.ctrl.view = "lobby"
            await action("apply-update", 400)
            self.ctrl.view = "home"
            self.assertTrue((await action("apply-update"))["installed"])
            apply.assert_called_once()
            await action("apply-update", 400)

    async def test_speed_test_and_full_pack_endpoints(self):
        ctrl = self.ctrl
        self.assertFalse(ctrl.snapshot()["allow_heavy_ai"])
        bench = dict(ms=5.2, p95Ms=8.5, heavySafe=True, testedAt=123, heavyTested=True)
        with patch("launcher.session.pro_ai.benchmark_pro_ai", return_value=bench) as run:
            status, reader = await self.request("POST /api/bench-ai")
            self.assertEqual(status, 200)
            state = json.loads(await reader.read())
            self.assertEqual(state["ai_bench"], bench)
            self.assertTrue(state["allow_heavy_ai"])
            self.assertEqual(json.loads(ctrl._prefs_path.read_text())["ai_bench"], bench)
            await ctrl.update_prefs({"heavy_ai": "off", "ai_bench": None})
            self.assertFalse(ctrl.allow_heavy_ai)
            self.assertEqual(ctrl.prefs["ai_bench"], bench)
            run.assert_called_once()
        with patch("launcher.session.pro_ai.benchmark_pro_ai", side_effect=ValueError("failed")):
            with self.assertRaises(ValueError):
                await ctrl.benchmark_pro_ai()
            await ctrl.update_prefs({"heavy_ai": "auto"})
            self.assertFalse(ctrl.allow_heavy_ai)
            await ctrl.update_prefs({"heavy_ai": "on"})
            self.assertTrue(ctrl.allow_heavy_ai)
        with self.assertRaises(ValueError):
            ctrl.install_bosses_plus()
        ctrl.env.update(boss_models=True)
        self.check.return_value = dict(models=2, boss_models=True, boss_plus_models=True)
        with patch("launcher.session.pro_ai.install_bosses_plus") as install:
            status, reader = await self.request("POST /api/install-bosses-plus")
            self.assertEqual(status, 200)
            await reader.read()
            await asyncio.gather(*ctrl._bg_tasks)
            self.assertEqual(ctrl.snapshot()["boss_plus_install"]["percent"], 100)
            self.assertEqual(ctrl.boss_tier, 2)
            ctrl.install_bosses_plus()
            install.assert_called_once()

    async def test_auto_bench_and_capability_mismatch(self):
        ctrl = self.ctrl
        ctrl.env.update(build="test", gameOk=True, buildOk=True, boss_models=True, boss_plus_models=True)
        bench = dict(ms=5, p95Ms=7, heavySafe=True, testedAt=456, heavyTested=True)
        with patch("launcher.session.pro_ai.benchmark_pro_ai", return_value=bench) as run:
            ctrl.auto_benchmark()
            await asyncio.gather(*ctrl._bg_tasks)
            ctrl.auto_benchmark()
            await asyncio.gather(*ctrl._bg_tasks)
            run.assert_called_once()
        ctrl.play_kind, ctrl.peer_connected, ctrl.view = "join", True, "lobby"
        ctrl.config.update(seed="42", rivals="pro", boss_mode="all", pro_speed="chill")
        for tier, expected in ((-1, 0), (True, 0), ("2", 0), (3, 0), (1, 1), (2, 2)):
            hello = dict(type="hello", build="test", models=2, boss_tier=tier, heavy_ok=True)
            await ctrl._handle_lobby_message(json.dumps(hello))
            self.assertEqual(ctrl.mutual_boss_tier, expected)
        spec = to_classic_spec(ctrl.config)
        launch = dict(type="launch", rev=ctrl.config_rev, spec=spec, walk=True, team=True,
                      bosses=True, boss_tier=2, heavy_ok=True)
        for gen, bad in enumerate((dict(boss_tier=1), dict(heavy_ok=False), dict(heavy_ok=1)), 1):
            ctrl.guest_ready = True
            with patch.object(ctrl, "_send_lobby") as send:
                await ctrl._handle_lobby_message(json.dumps(dict(launch, gen=gen, **bad)))
                self.assertEqual(send.call_args.args[0]["type"], "launch_failed")
                self.assertFalse(ctrl.launch_in_progress)
        ctrl.config["boss_mode"] = "off"
        self.assertEqual(ctrl._launch_ai(to_classic_spec(ctrl.config)),
                         dict(bosses=False, boss_tier=0, heavy_ok=False))

    async def test_guest_rejects_unconsented_launch_and_bounds_peer_messages(self):
        import base64
        import zlib
        from launcher.session import decode_direct_code

        ctrl = self.ctrl
        ctrl.env.update(build="test", gameOk=True, buildOk=True, boss_models=False)
        ctrl.play_kind, ctrl.peer_connected, ctrl.view = "join", True, "lobby"
        ctrl.config.update(seed="42", rivals="pro")
        spec = to_classic_spec(ctrl.config)
        launch = dict(type="launch", rev=ctrl.config_rev, spec=spec, walk=True, team=True,
                      bosses=False, boss_tier=0, heavy_ok=False)

        # Unreadied guest must reject remote launch without spawning the game
        # and clear both readiness flags so guest stays in sync with host cleanup.
        ctrl.host_ready, ctrl.guest_ready = True, False
        with patch.object(ctrl, "_send_lobby") as send:
            await ctrl._handle_lobby_message(json.dumps(dict(launch, gen=1)))
            self.assertEqual(send.call_args.args[0]["type"], "launch_failed")
            self.assertIn("not ready", send.call_args.args[0]["reason"])
            self.assertFalse(ctrl.launch_in_progress)
            self.assertFalse(ctrl.host_ready)
            self.assertFalse(ctrl.guest_ready)
            self.assertEqual(ctrl.view, "lobby")

        # Benchmarking guest must reject remote launch, clear both ready flags,
        # and still allow a clean retry once benchmarking ends and both re-ready.
        ctrl.host_ready, ctrl.guest_ready, ctrl.bench_running = True, True, True
        with patch.object(ctrl, "_send_lobby") as send:
            await ctrl._handle_lobby_message(json.dumps(dict(launch, gen=2)))
            self.assertEqual(send.call_args.args[0]["type"], "launch_failed")
            self.assertIn("speed test", send.call_args.args[0]["reason"])
            self.assertFalse(ctrl.launch_in_progress)
            self.assertFalse(ctrl.host_ready)
            self.assertFalse(ctrl.guest_ready)
        ctrl.bench_running = False
        ctrl._run_game = AsyncMock()
        ctrl.host_ready = ctrl.guest_ready = True
        await ctrl._handle_lobby_message(json.dumps(dict(launch, gen=3)))
        self.assertTrue(ctrl.launch_in_progress)
        await ctrl._game_task
        ctrl.view, ctrl.launch_in_progress = "lobby", False

        # Peer metadata is bounded and sanitized; oversized messages are ignored.
        await ctrl._handle_lobby_message(json.dumps(dict(
            type="hello", build="test", models=1, platform="x" * 200)))
        self.assertEqual(len(ctrl.peer_platform), 32)
        await ctrl._handle_lobby_message(json.dumps(dict(
            type="config", rev=ctrl.config_rev + 1, config=ctrl.config,
            changed=["length", "not_a_real_key", 123, "difficulty"])))
        self.assertEqual(ctrl.last_changed, ["length", "difficulty"])
        prev_rev = ctrl.config_rev
        await ctrl._handle_lobby_message(json.dumps(dict(
            type="config", rev=prev_rev + 1, config=ctrl.config, note="a" * 20000)))
        self.assertEqual(ctrl.config_rev, prev_rev)

        # Direct code rejects zip bombs and oversized invite strings.
        bomb = base64.urlsafe_b64encode(zlib.compress(b"v=0\r\n" + b"a" * 100000, 9)).decode("ascii")
        with self.assertRaisesRegex(ValueError, "maximum size"):
            decode_direct_code(f"LHHOST.test.0.{bomb}", "LHHOST", "test")
        with self.assertRaisesRegex(ValueError, "too long"):
            decode_direct_code("LHHOST.test.0." + ("A" * 9000), "LHHOST", "test")
        with self.assertRaisesRegex(ValueError, "Damaged connection code"):
            decode_direct_code("LHHOST.test.0.!!!notbase64!!!", "LHHOST", "test")

    async def test_http_server_input_hardening(self):
        async def raw_req(payload: bytes) -> int:
            reader, writer = await asyncio.open_connection(self.server.host, self.server.port)
            self.addCleanup(writer.close)
            writer.write(payload)
            await writer.drain()
            header = await reader.readuntil(b"\r\n\r\n")
            return int(header.split()[1])

        host = f"{self.server.host}:{self.server.port}"
        tok = self.server.token
        # Negative and non-numeric Content-Length return 400 (never 500).
        for bad_len in ("-5", "abc"):
            status = await raw_req(
                f"POST /api/refresh HTTP/1.1\r\nHost: {host}\r\nX-Launcher-Token: {tok}\r\n"
                f"Content-Length: {bad_len}\r\n\r\n".encode()
            )
            self.assertEqual(status, 400)
        # Excessive headers return 400.
        many = "".join(f"X-Pad-{i}: 1\r\n" for i in range(70))
        status = await raw_req(f"GET /api/state HTTP/1.1\r\nHost: {host}\r\n{many}\r\n".encode())
        self.assertEqual(status, 400)
        # POST rejects query-string token without X-Launcher-Token header.
        status = await raw_req(
            f"POST /api/refresh?token={tok} HTTP/1.1\r\nHost: {host}\r\nContent-Length: 2\r\n\r\n{{}}".encode()
        )
        self.assertEqual(status, 403)

    async def test_incomplete_bench_rejected_and_launch_blocked_during_bench(self):
        from launcher.config import load_prefs, save_prefs
        ctrl = self.ctrl
        # Missing heavyTested must not enable heavy AI or skip auto_benchmark.
        save_prefs(dict(ctrl.prefs, heavy_ai="auto",
                        ai_bench=dict(ms=4.0, p95Ms=5.0, heavySafe=True, testedAt=999)),
                   ctrl._prefs_path)
        loaded = load_prefs(ctrl._prefs_path)
        self.assertFalse(loaded["allow_heavy_ai"])
        self.assertFalse(loaded["ai_bench"]["heavySafe"])
        ctrl.prefs = loaded
        ctrl.env.update(build="test", gameOk=True, buildOk=True, boss_models=True)
        with patch("launcher.session.pro_ai.benchmark_pro_ai",
                   return_value=dict(ms=4.0, p95Ms=5.0, heavySafe=True, testedAt=1000, heavyTested=True)) as run:
            ctrl.auto_benchmark()
            await asyncio.gather(*ctrl._bg_tasks)
            run.assert_called_once()
        # Running benchmark blocks both local launch and online ready-up.
        ctrl.view, ctrl.play_kind, ctrl.bench_running = "lobby", "solo", True
        with self.assertRaisesRegex(ValueError, "AI speed test"):
            await ctrl.launch_run()
        ctrl.play_kind, ctrl.peer_connected = "host", True
        with self.assertRaisesRegex(ValueError, "AI speed test"):
            await ctrl.set_ready(True)
        ctrl.bench_running = False

    async def test_boss_install_and_mutual_capability(self):
        ctrl = self.ctrl
        ctrl.env.update(build="test")
        self.check.return_value = dict(models=1, boss_models=True, build="test")
        def install(base, source, *, windows, progress):
            progress(dict(stage="verifying", fighter="Fox", index=1, total=7, percent=61))
        with patch("launcher.session.pro_ai.install_bosses", side_effect=install) as prepare:
            status, reader = await self.request("POST /api/install-bosses")
            self.assertEqual(status, 200)
            await reader.read()
            await asyncio.gather(*ctrl._bg_tasks)
            self.assertEqual(ctrl.snapshot()["boss_install"]["percent"], 100)
            self.assertTrue(ctrl.snapshot()["boss_models"])
            ctrl.install_bosses()
            prepare.assert_called_once()
        ctrl.play_kind = "host"
        for value in (None, False, "true", True):
            await ctrl._handle_lobby_message(json.dumps(dict(type="hello", build="test", models=1, boss_models=value)))
            self.assertEqual(ctrl.mutual_bosses, value is True)
        ctrl.env["boss_models"] = False
        self.assertFalse(ctrl.mutual_bosses)

    async def test_boss_repair_has_no_effect_on_plus(self):
        self.ctrl.env.update(models=2)
        with patch("launcher.session.pro_ai.install_bosses", side_effect=ValueError("bad hash")) as install:
            for _ in range(2):
                self.ctrl.install_bosses()
                self.ctrl.install_bosses()
                await asyncio.gather(*self.ctrl._bg_tasks)
                state = self.ctrl.snapshot()
                self.assertIn("bad hash", state["boss_install"]["error"])
                self.assertFalse(state["boss_models"])
                self.assertEqual(state["mutualModels"], 2)
                self.assertFalse(state["plusInstall"]["error"])
            self.assertEqual(install.call_count, 2)

    async def test_launch_freezes_mutual_pack_and_rejects_unagreed_bosses(self):
        ctrl = self.ctrl
        ctrl.env.update(build="test", boss_models=True)
        ctrl.play_kind, ctrl.peer_connected, ctrl.view = "host", True, "lobby"
        ctrl.config.update(rivals="pro", seed="33")
        ctrl._run_game = AsyncMock()
        with patch.object(ctrl, "_send_lobby") as send:
            ctrl._send_hello()
            self.assertIs(send.call_args.args[0]["boss_models"], True)
            for mutual in (False, True):
                ctrl.peer_boss_tier = int(mutual)
                ctrl.guest_ready = True
                await ctrl.launch_run()
                launch = send.call_args.args[0]
                self.assertIs(launch["bosses"], mutual)
                ctrl.peer_boss_tier = int(not mutual)
                self.assertIs(bool(ctrl.active_boss_tier), mutual)
                await ctrl._game_task
                ctrl.view, ctrl.launch_in_progress = "lobby", False
            ctrl.play_kind = "join"
            ctrl.guest_ready = True
            await ctrl._handle_lobby_message(json.dumps(launch))
            self.assertEqual(send.call_args.args[0]["type"], "launch_failed")
            self.assertFalse(ctrl.launch_in_progress)
            ctrl.peer_boss_tier = 1
            ctrl.guest_ready = True
            await ctrl._handle_lobby_message(json.dumps(dict(launch, gen=3)))
            self.assertTrue(ctrl.launch_in_progress and bool(ctrl.active_boss_tier))
            await ctrl._game_task

    async def test_stream_progress_single_install_and_already_installed(self):
        from native import pro_ai
        self.enterContext(patch("sys.platform", "linux"))
        release = threading.Event()
        main = threading.get_ident()

        def install(base, source, *, windows, progress):
            self.assertNotEqual(threading.get_ident(), main)
            self.assertEqual((base, source, windows), (pro_ai.CACHE, None, False))
            for percent in range(20, 70):
                progress(dict(stage="downloading", fighter="Captain Falcon", index=3, total=3, percent=percent))
            self.assertTrue(release.wait(5))

        status, stream = await self.request("GET /api/events")
        self.assertEqual(status, 200)

        async def next_state():
            data = await asyncio.wait_for(stream.readuntil(b"\n\n"), 2)
            return json.loads(data.removeprefix(b"data: "))

        self.check.return_value = {"models": 2}
        with patch("launcher.session.pro_ai.prepare_plus", side_effect=install) as prepare:
            self.assertFalse((await next_state())["plusInstall"]["running"])
            await self.post(403, token=False)
            prepare.assert_not_called()
            try:
                self.assertTrue((await self.post())["plusInstall"]["running"])
                self.assertTrue((await next_state())["plusInstall"]["running"])
                update = (await next_state())["plusInstall"]
                self.assertIn("Downloading Captain Falcon (3/3)", update["status"])
                self.assertGreaterEqual(update["percent"], 20)
                self.assertTrue((await self.post())["plusInstall"]["running"])
            finally:
                release.set()
            for _ in range(6):  # Throttled snapshots, not one per chunk.
                final = await next_state()
                if not final["plusInstall"]["running"]:
                    break
            self.assertFalse(final["plusInstall"]["running"])
            self.assertEqual(final["plusInstall"]["percent"], 100)
            self.assertEqual((final["env"]["models"], final["mutualModels"]), (2, 2))
            self.assertIn("7 neural-net", final["summary"]["bullets"][1])
            self.assertEqual((await self.post())["plusInstall"]["percent"], 100)
            prepare.assert_called_once()

    async def test_first_setup_streams_once_and_launch_waits_for_it(self):
        ctrl = self.ctrl
        ctrl.env = {"needsFirstSetup": True, "gameOk": False, "buildOk": True, "disc": {"ok": True}}
        self.check.return_value = ctrl.env
        gate = threading.Event()
        main = threading.get_ident()

        def setup(progress):
            self.assertNotEqual(threading.get_ident(), main)
            for i in range(50):
                progress(dict(stage="downloading", bytes=1024**2, totalBytes=2*1024**2, percent=i))
            self.assertTrue(gate.wait(4))
            progress(dict(stage="verifying", percent=95))
            progress(dict(stage="extracting", percent=98))
            self.check.return_value = dict(ctrl.env, needsFirstSetup=False, gameOk=True)

        ctrl.peer_connected = True
        stream = ctrl.subscribe()
        with patch("native.guest.setup", side_effect=setup) as install, patch.object(ctrl, "_send_hello") as hello:
            try:
                status, reader = await self.request("POST /api/install-game")
                self.assertEqual(status, 200)
                self.assertTrue(json.loads(await reader.read())["gameInstall"]["running"])
                await stream.get()
                state = (await asyncio.wait_for(stream.get(), 2))["gameInstall"]
                self.assertIn("MB", state["status"])
                self.assertTrue(ctrl.install_game()["gameInstall"]["running"])
                launch = asyncio.create_task(ctrl._require_ready_disc())
                await asyncio.sleep(0)
                self.assertFalse(launch.done())
            finally:
                gate.set()
            await asyncio.wait_for(launch, 3)
            await asyncio.gather(*ctrl._bg_tasks)
            self.assertLess(stream.qsize(), 10)
            self.assertEqual(ctrl.snapshot()["gameInstall"]["percent"], 100)
            self.assertTrue(ctrl.env["gameOk"])
            hello.assert_called_once()
            self.assertIn("already", ctrl.install_game()["gameInstall"]["status"])
            install.assert_called_once()

    async def test_game_install_errors_are_retryable_and_never_run_on_linux(self):
        with patch("native.guest.setup", side_effect=[OSError("offline"), None]) as setup:
            status, reader = await self.request("POST /api/install-game")
            self.assertEqual(status, 400)
            self.assertIn("Windows", json.loads(await reader.read())["error"])
            setup.assert_not_called()
            self.ctrl.env = self.check.return_value = {"needsFirstSetup": True}
            for reason in ("offline", "verify"):
                self.ctrl.install_game()
                await asyncio.gather(*self.ctrl._bg_tasks)
                self.assertFalse(self.ctrl.game_install["running"])
                self.assertIn(reason, self.ctrl.game_install["error"])

    async def test_base_removed_since_detection_never_starts_a_download(self):
        with patch("launcher.session.model_base", return_value=Path(self.tmp.name) / "missing"), \
                patch("urllib.request.urlopen") as download:
            await self.post()
            await asyncio.gather(*self.ctrl._bg_tasks)
            download.assert_not_called()
            state = self.ctrl.snapshot()["plusInstall"]
            self.assertFalse(state["running"])
            self.assertIn("base game files", state["error"])

    async def test_missing_base_and_retry_after_windows_failure(self):
        from native import windows
        self.ctrl.env = {"models": 0}
        with patch("launcher.session.pro_ai.prepare_plus") as prepare:
            self.assertIn("base", (await self.post(400))["error"])
            prepare.assert_not_called()
            self.ctrl.env = {"models": 1}
            with patch("sys.platform", "win32"):
                for error in (OSError("offline"), ValueError("SHA-256 mismatch")):
                    prepare.side_effect = error
                    self.assertTrue((await self.post())["plusInstall"]["running"])
                    await asyncio.gather(*self.ctrl._bg_tasks)
                    state = self.ctrl.snapshot()
                    self.assertFalse(state["plusInstall"]["running"])
                    self.assertIn(str(error), state["plusInstall"]["error"])
                    self.assertEqual(state["mutualModels"], 1)
                    self.assertEqual(prepare.call_args.args, (windows.GAME, None))
                    self.assertTrue(prepare.call_args.kwargs["windows"])
            self.assertEqual(prepare.call_count, 2)


@unittest.skipUnless(HAS_AIORTC, "aiortc not installed in this Python interpreter")
class PersistentRoomAndServerTests(unittest.TestCase):
    def setUp(self):
        from unittest.mock import patch
        self.tmp = tempfile.TemporaryDirectory()
        # Loopback tests use synthetic capabilities even on hosts without a disc or models.
        for name, value in (("check_environment", {}), ("pro_ai.ready", 1)):
            mock = patch("launcher.session." + name, return_value=value)
            mock.start()
            self.addCleanup(mock.stop)
        self.srv = LocalSignalServer("127.0.0.1", 0).start()

    def tearDown(self):
        self.srv.stop()
        self.tmp.cleanup()

    def _make_controller(self, name: str, *, models: int, game_launcher):
        from launcher.session import LauncherController

        prefs_path = Path(self.tmp.name) / f"{name}.json"
        ctrl = LauncherController(prefs_path=prefs_path, game_launcher=game_launcher, stun_servers=[])
        ctrl.prefs["signal_url"] = self.srv.url
        ctrl.env = {
            "platform": "linux",
            "build": version(),
            "buildOk": True,
            "gameOk": True,
            "needsFirstSetup": False,
            "models": models,
            "modelsLabel": f"{models} pack",
            "adapter": "visible",
            "disc": {"ok": True, "path": "/fake/disc.iso", "message": "OK"},
            "ready": True,
        }
        # Avoid disk check overwriting mocked env inside _require_ready_disc
        ctrl._require_ready_disc = AsyncMock()
        return ctrl

    def test_guest_rejects_stale_invalid_or_repeated_launch(self):
        async def run():
            starts = []

            async def game(**kwargs):
                starts.append(kwargs["gen"])
                await asyncio.Event().wait()

            guest = self._make_controller("guard", models=1, game_launcher=game)
            guest.play_kind, guest.peer_connected = "join", True
            guest.view = "lobby"
            guest.config_rev = 3
            guest.guest_ready = True
            msg = dict(type="launch", gen=6, rev=3, spec=to_classic_spec(guest.config), walk=True, team=True)

            async def receive(**changes):
                await guest._handle_lobby_message(json.dumps({**msg, **changes}))
                await asyncio.sleep(0)

            try:
                await receive(rev=2)
                self.assertFalse(starts)
                await receive(rev=4)
                await receive(gen=True)
                guest.view = "connecting"
                await receive()
                guest.view = "lobby"
                guest.guest_ready = True
                await receive(gen=1, spec=None)
                guest.guest_ready = True
                await receive(gen=2, spec="7-normal-random")
                guest.guest_ready = True
                await receive(gen=3, spec="7-normal-123")
                # A rejected launch consumes its generation, too.
                guest.guest_ready = True
                await receive(gen=4, spec=to_classic_spec(dict(guest.config, friendly_fire=False)))
                guest.guest_ready = True
                await receive(gen=5, spec=to_classic_spec(dict(guest.config, launch="spicy")))
                self.assertFalse(starts)
                guest.guest_ready = True
                await receive()
                await receive(gen=7)
                self.assertEqual(starts, [6])
                await guest.return_to_lobby()
                guest.guest_ready = True
                await receive()
                await receive(gen=3)
                for gen, scaling in enumerate(("1v1", "outnumbered"), 8):
                    guest.guest_ready = True
                    solo = dict(guest.config, solo_scaling=scaling)
                    await receive(gen=gen, spec=to_classic_spec(solo, play_kind="solo"))
                    self.assertFalse(guest.guest_ready)
                self.assertEqual(starts, [6])
                self.assertEqual(guest.view, "lobby")
            finally:
                await guest.disconnect()

        asyncio.run(run())

    def test_launch_reserved_before_first_yield(self):
        async def run():
            starts = []

            async def game(**kwargs):
                starts.append(kwargs["gen"])
                await asyncio.Event().wait()

            ctrl = self._make_controller("rapid", models=1, game_launcher=game)
            for kind in ("solo", "host"):
                ctrl.play_kind, ctrl.view = kind, "lobby"
                ctrl.peer_connected = ctrl.guest_ready = kind == "host"
                await asyncio.gather(ctrl.launch_run(), ctrl.launch_run())
                self.assertTrue(ctrl.launch_in_progress)
                self.assertEqual(ctrl.view, "playing")
                await ctrl.return_to_lobby()
                self.assertFalse(ctrl.launch_in_progress)
                self.assertEqual(ctrl.view, "lobby")
            self.assertEqual(starts, [0, 1])
            await ctrl.disconnect()

        asyncio.run(run())

    def test_failure_and_manual_return_keep_the_same_room(self):
        from unittest.mock import patch

        async def run():
            running = set()

            async def game(seat, gen, **kwargs):
                if gen == 2 and seat == 1:
                    raise OSError("Guest process failed to start")
                running.add(seat)
                try:
                    await asyncio.Event().wait()
                finally:
                    running.remove(seat)

            async def until(predicate):
                for _ in range(300):
                    if predicate():
                        return
                    await asyncio.sleep(.02)
                self.fail(f"Timed out waiting for peers {[(c.view, c.error_text) for c in peers]}")

            host, guest = peers = [self._make_controller(name, models=1, game_launcher=game)
                                   for name in ("host", "guest")]
            try:
                await host.start_host(method="direct", lan=True)
                await guest.start_join(method="direct", code=host.direct_offer_code)
                await host.complete_host_direct(guest.direct_answer_code)
                await until(lambda: all(c.view == "lobby" and c.peer_models == 1 for c in peers))
                connections = [c._pc for c in peers]
                with patch("launcher.session.pro_ai.ready", side_effect=[ValueError("Missing model"), 1]):
                    await asyncio.gather(host.set_ready(True), guest.set_ready(True))
                    await until(lambda: all("Missing model" in c.error_text for c in peers))
                for gen in range(1, 5):
                    if gen > 1:
                        await asyncio.gather(host.set_ready(True), guest.set_ready(True))
                        if gen == 2:
                            await until(lambda: all("Guest process" in c.error_text for c in peers))
                        else:
                            await until(lambda: len(running) == 2)
                            self.assertTrue(all(c.active_gen == gen for c in peers))
                            host._send_lobby({"type": "launch_failed", "gen": 2, "reason": "stale"})
                            await asyncio.sleep(.05)
                            self.assertEqual(len(running), 2)
                            await peers[gen % 2].return_to_lobby()
                    await until(lambda: all(c.view == "lobby" for c in peers))
                    self.assertFalse(running)
                    for c, pc in zip(peers, connections):
                        self.assertIs(c._pc, pc)
                        self.assertTrue(c.peer_connected)
                        self.assertFalse(c.host_ready or c.guest_ready or c.launch_in_progress)
                        self.assertIsNone(c.active_gen)
                        self.assertEqual(bool(c.error_text), gen <= 2)
            finally:
                for c in peers:
                    await c.disconnect()

        asyncio.run(run())

    def test_persistent_room_two_runs_without_reconnecting(self):
        from launcher.session import GEN_TAG

        async def run():
            launched = []
            release_run1 = asyncio.Event()
            release_run2 = asyncio.Event()
            received_host = []
            received_guest = []

            async def fake_game(seat, gen, spec, walk, team, send):
                launched.append((seat, gen, spec, team))
                if gen == 1:
                    await asyncio.wait_for(release_run1.wait(), timeout=10)
                else:
                    await asyncio.wait_for(release_run2.wait(), timeout=10)

            host = self._make_controller("host", models=2, game_launcher=fake_game)
            guest = self._make_controller("guest", models=1, game_launcher=fake_game)

            host.env.update(boss_models=True, boss_plus_models=True)
            guest.env.update(boss_models=True)
            await host.update_prefs({"heavy_ai": "on"})
            await guest.update_prefs({"heavy_ai": "off"})
            try:
                # 1) Host creates room -> Guest joins via short code
                await host.start_host(method="room", lan=True)
                self.assertEqual(host.view, "connecting")
                code = host.display_code
                self.assertTrue(code.startswith("HEART-"))

                await guest.start_join(method="room", code=code)

                # Wait for both to connect and exchange hello
                for _ in range(120):
                    if host.view == "lobby" and guest.view == "lobby" and host.peer_models is not None and guest.peer_models is not None:
                        break
                    await asyncio.sleep(0.1)
                self.assertEqual(host.view, "lobby")
                self.assertEqual(guest.view, "lobby")
                self.assertIsNotNone(host.rtt_ms)
                # Mutual models = min(2, 1) = 1
                self.assertEqual(host.mutual_models, 1)
                self.assertEqual(guest.mutual_models, 1)

                # 2) Host changes mode & difficulty -> synced live to Guest
                await host.update_config({"mode": "doubles", "difficulty": "hard", "length": 7})
                for _ in range(50):
                    if guest.config["mode"] == "doubles" and guest.config["difficulty"] == "hard":
                        break
                    await asyncio.sleep(0.05)
                self.assertEqual(guest.config["mode"], "doubles")
                self.assertEqual(guest.config["difficulty"], "hard")
                self.assertEqual(guest.config["length"], 7)

                # Wire mock relay sinks to verify generation framing
                host._relay_receive = received_host.append
                guest._relay_receive = received_guest.append

                # 3) Both ready up -> Generation 1 launches automatically
                await guest.set_ready(True)
                for _ in range(50):
                    if host.guest_ready:
                        break
                    await asyncio.sleep(0.05)
                self.assertTrue(host.guest_ready)

                await host.launch_run()
                for _ in range(80):
                    if host.view == "playing" and guest.view == "playing" and len(launched) == 2:
                        break
                    await asyncio.sleep(0.05)
                self.assertEqual(host.view, "playing")
                self.assertEqual(guest.view, "playing")
                self.assertEqual(host.active_gen, 1)
                self.assertEqual(guest.active_gen, 1)
                for peer in (host, guest):
                    self.assertEqual(peer.active_boss_tier, 1)
                    self.assertFalse(peer.active_heavy_ok)
                # Exact same resolved spec on both sides!
                self.assertEqual(launched[0][2], launched[1][2])
                self.assertTrue(all(launch[3] for launch in launched))

                # Verify framed gen-1 Arena packet delivery once both peers are in gen 1
                host._send_arena_framed(b"\x01hello-gen1")
                for _ in range(40):
                    if b"\x01hello-gen1" in received_guest:
                        break
                    await asyncio.sleep(0.05)
                self.assertIn(b"\x01hello-gen1", received_guest)

                # 4) End Run #1 -> BOTH return to persistent Lobby WITHOUT reconnecting!
                release_run1.set()
                for _ in range(60):
                    if host.view == "lobby" and guest.view == "lobby":
                        break
                    await asyncio.sleep(0.05)
                self.assertEqual(host.view, "lobby")
                self.assertEqual(guest.view, "lobby")
                self.assertTrue(host.peer_connected)
                self.assertTrue(guest.peer_connected)
                self.assertFalse(host.host_ready)
                self.assertFalse(guest.guest_ready)

                guest.env["boss_plus_models"] = True
                await guest.update_prefs({"heavy_ai": "on"})
                for _ in range(50):
                    if host.mutual_boss_tier == 2 and host.mutual_heavy_ok:
                        break
                    await asyncio.sleep(0.01)
                # 5) Change difficulty to Very Hard and launch Run #2 on SAME WebRTC connection!
                await host.update_config({"mode": "bossrush", "difficulty": "veryhard", "roster": "grid", "special": "occasional",
                                          "twists": ["giant", "tiny_swarm"],
                                          "boss_mode": "all", "pro_speed": "chill",
                                          "friendly_fire": False, "launch": "party"})
                for _ in range(50):
                    if guest.config["difficulty"] == "veryhard":
                        break
                    await asyncio.sleep(0.05)
                self.assertEqual(guest.config["difficulty"], "veryhard")

                host._relay_receive = received_host.append
                guest._relay_receive = received_guest.append

                await guest.set_ready(True)
                for _ in range(50):
                    if host.guest_ready:
                        break
                    await asyncio.sleep(0.05)
                await host.launch_run()
                for _ in range(80):
                    if host.active_gen == 2 and guest.active_gen == 2 and len(launched) == 4:
                        break
                    await asyncio.sleep(0.05)
                self.assertEqual(host.active_gen, 2)
                self.assertEqual(guest.active_gen, 2)
                self.assertIn("-veryhard-", launched[2][2])
                self.assertTrue(launched[2][2].endswith("-bossrush-occasional:5-ff0:kb150-all-chill"))
                for peer in (host, guest):
                    self.assertEqual(peer.active_boss_tier, 2)
                    self.assertTrue(peer.active_heavy_ok)
                self.assertEqual(guest.config["twists"], ["giant", "tiny_swarm"])
                self.assertEqual(launched[2][2], launched[3][2])
                self.assertFalse(any(launch[3] for launch in launched[2:]))

                # Stale Gen-1 datagram must be silently dropped during Gen-2, while Gen-2 arrives!
                guest._arena_ch.send(bytes([GEN_TAG, 1]) + b"\x01stale-packet")
                guest._send_arena_framed(b"\x02hello-gen2")
                for _ in range(40):
                    if b"\x02hello-gen2" in received_host:
                        break
                    await asyncio.sleep(0.05)
                self.assertIn(b"\x02hello-gen2", received_host)
                self.assertNotIn(b"\x01stale-packet", received_host)

                release_run2.set()
                for _ in range(60):
                    if host.view == "lobby" and guest.view == "lobby":
                        break
                    await asyncio.sleep(0.05)
                self.assertTrue(host.peer_connected)
            finally:
                await host.disconnect()
                await guest.disconnect()

        asyncio.run(run())

    def test_apply_is_atomic_and_guest_preferences_stay_local(self):
        from launcher.config import load_prefs
        from launcher.modes import encode_run_code

        async def run():
            ctrl = self._make_controller("atomic", models=0, game_launcher=None)
            ctrl.play_kind = "host"
            ctrl.view = "lobby"
            ctrl.host_ready = True
            before = ctrl.snapshot()
            settings = dict(default_config("adventure"), seed="123")
            with patch("launcher.session.save_prefs", side_effect=OSError("disk full")):
                with self.assertRaisesRegex(OSError, "disk full"):
                    await ctrl.apply_run_code(encode_run_code(settings, play_kind="host"))
            self.assertEqual(ctrl.snapshot(), before)
            ctrl.play_kind = "join"
            await ctrl._handle_lobby_message(json.dumps({"type": "config", "rev": 2, "config": settings}))
            await ctrl.update_prefs({"chimes": False})
            self.assertEqual(ctrl.config, settings)
            prefs = load_prefs(Path(self.tmp.name) / "atomic.json")
            self.assertEqual(prefs["config"], before["config"])
            self.assertFalse(prefs["chimes"])

        asyncio.run(run())

    def test_online_run_codes_and_preset_sync(self):
        from launcher.modes import boss_rush, daily_challenge, decode_run_code, encode_run_code

        async def run():
            host = self._make_controller("p1", models=2, game_launcher=None)
            guest = self._make_controller("p2", models=1, game_launcher=None)

            async def synced():
                for _ in range(100):
                    if host.view == guest.view == "lobby" and host.config_rev == guest.config_rev:
                        break
                    await asyncio.sleep(.05)
                self.assertEqual(host.view, "lobby")
                self.assertEqual(guest.config_rev, host.config_rev)
                self.assertEqual(host.config, guest.config)

            try:
                await host.start_host(method="direct", lan=True)
                await guest.start_join(method="direct", code=host.direct_offer_code)
                await host.complete_host_direct(guest.direct_answer_code)
                await synced()
                code = (await guest.copy_run_code())["code"]
                await synced()
                self.assertNotEqual(host.config["seed"], "random")
                self.assertEqual(decode_run_code(code), dict(guest.config, partner_mode="pro", partner_level="pro"))
                self.assertFalse(code.startswith("LHRUN.4."))
                for peer in (host, guest):
                    with self.assertRaisesRegex(ValueError, "Solo"):
                        await peer.apply_run_code(encode_run_code(default_config()))
                await host.set_ready(True)
                rev = host.config_rev
                self.assertEqual((await host.copy_run_code())["code"], code)
                self.assertEqual(rev, host.config_rev)
                self.assertTrue(host.host_ready)
                for action in (guest.apply_run_code(code), guest.apply_daily(), guest.apply_boss_rush(),
                               host.apply_run_code("bad")):
                    with self.assertRaises(ValueError):
                        await action
                self.assertTrue(host.host_ready)
                self.assertEqual(rev, host.config_rev)
                await host.update_config({"seed": "random"})
                code = (await host.copy_run_code())["code"]
                await synced()
                self.assertEqual(code, (await guest.copy_run_code())["code"])
                self.assertFalse(guest.host_ready)
                custom = dict(default_config("roguelike"), seed="0", walk=False, roster="grid", partner_mode="cpu",
                              twists=["hyper"], friendly_fire=False, launch="spicy")
                await host.apply_run_code(encode_run_code(custom))
                await synced()
                self.assertEqual(guest.config, dict(custom, partner_mode="none"))
                await host.apply_daily()
                await synced()
                self.assertEqual(guest.config, daily_challenge()["config"])
                self.assertIn("Daily Challenge", guest.last_run_note)
                await host.set_ready(True)
                await host.apply_boss_rush()
                await synced()
                self.assertFalse(host.host_ready or guest.host_ready)
                self.assertEqual(guest.config, boss_rush())
                self.assertIn("Boss Rush", guest.last_run_note)
                await host.update_config({"mode": "allstar"})
                self.assertEqual(host.config, default_config())
                await host.update_config({"mode": "bossrush"})
                self.assertEqual(host.config, default_config("bossrush"))
                await host.update_config({"length": 25})
                await synced()
                self.assertEqual(guest.config, default_config("bossrush", length=25))
                await host.apply_preset("launch_party")
                await synced()
                party = guest.config
                self.assertIn("Launch Party", guest.last_run_note)
                await guest.favorite("save", 2)
                await host.favorite("save", 1)
                await host.apply_preset("ironman_pro")
                await synced()
                self.assertEqual(guest.config["rivals"], "pro")
                for action in (guest.apply_preset("boss_rush"), guest.favorite("load", 2),
                               guest.load_seed(dict(party, seed="42"))):
                    with self.assertRaisesRegex(ValueError, "host"):
                        await action
                await host.favorite("load", 1)
                await synced()
                self.assertEqual(guest.config, party)
                await host.load_seed(dict(party, seed="42"))
                await synced()
                self.assertEqual(guest.config["seed"], "42")
                self.assertIn("Loaded seed 42", guest.last_run_note)
                await host.update_config({"difficulty": "hard"})
                await synced()
                self.assertFalse(guest.last_run_note)
            finally:
                await host.disconnect()
                await guest.disconnect()

        asyncio.run(run())

    def test_direct_offline_code_handshake(self):
        async def run():
            host = self._make_controller("host_dir", models=2, game_launcher=None)
            guest = self._make_controller("guest_dir", models=1, game_launcher=None)
            try:
                await host.start_host(method="direct", lan=True)
                self.assertTrue(host.direct_offer_code.startswith("LHHOST."))
                await guest.start_join(method="direct", code=host.direct_offer_code)
                self.assertTrue(guest.direct_answer_code.startswith("LHJOIN."))
                await host.complete_host_direct(guest.direct_answer_code)
                for _ in range(100):
                    if host.view == "lobby" and guest.view == "lobby":
                        break
                    await asyncio.sleep(0.1)
                self.assertEqual(host.view, "lobby")
                self.assertEqual(guest.view, "lobby")
                # An explicit guest install updates both ends of the existing room.
                async def wait_for_models(count):
                    while (host.mutual_models, guest.mutual_models) != (count, count):
                        await asyncio.sleep(.01)

                await asyncio.wait_for(wait_for_models(1), 2)
                with patch("launcher.session.pro_ai.prepare_plus"), \
                        patch("launcher.session.check_environment", return_value={**guest.env, "models": 2}):
                    guest.install_plus()
                    await asyncio.wait_for(wait_for_models(2), 2)
                self.assertEqual(host.peer_models, 2)
                self.assertTrue(host.peer_connected and guest.peer_connected)
            finally:
                await host.disconnect()
                await guest.disconnect()

        asyncio.run(run())

    def test_window_close_reconnect_and_no_browser(self):
        from launcher.server import LauncherServer

        async def run():
            ctrl = self._make_controller("window", models=0, game_launcher=None)
            server = await LauncherServer(ctrl).start()

            async def connect():
                reader, writer = await asyncio.open_connection(server.host, server.port)
                writer.write((f"GET /api/events?token={server.token} HTTP/1.1\r\n"
                              f"Host: {server.host}:{server.port}\r\n\r\n").encode())
                await reader.readuntil(b"\n\n")
                return writer

            try:
                (await connect()).close()
                await asyncio.sleep(.1)
                self.assertFalse(server._shutdown_event.is_set())
                server.watch_window(grace=.05)
                first = await connect()
                first.close()
                second = await connect()
                await asyncio.sleep(.1)
                self.assertFalse(server._shutdown_event.is_set())
                second.close()
                await asyncio.wait_for(server.wait_closed(), 1)
            finally:
                await server.stop()

        asyncio.run(run())

    def test_report_endpoint_uses_latest_local_session_on_both_platforms(self):
        from launcher.server import LauncherServer
        from native import diagnostics
        import os

        async def run():
            ctrl = self._make_controller("reports", models=0, game_launcher=None)
            ctrl.play_kind = "join"
            server = await LauncherServer(ctrl).start()

            def post():
                req = urllib.request.Request(server.url + "/api/report", data=b"{}",
                                             headers={"X-Launcher-Token": server.token})
                try:
                    with urllib.request.urlopen(req, timeout=5) as response:
                        return response.status, json.load(response)
                except urllib.error.HTTPError as exc:
                    return exc.code, json.load(exc)

            root = Path(self.tmp.name) / "App"
            arena = root / ".local/arena"
            try:
                with patch("launcher.session.ROOT", root):
                    status, body = await asyncio.to_thread(post)
                    self.assertEqual(status, 400)
                    self.assertIn("session", body["error"])
                    for i, (platform, location, filename) in enumerate((
                        ("linux", "0", "output"), ("linux", "1", "output"),
                        ("win32", "0", "campaign.log"), ("win32", "", "campaign.log"),
                    )):
                        folder = arena / f"play.private{i}" / location
                        folder.mkdir(parents=True)
                        log = folder / filename
                        log.write_text(f"SECRET\nplay: local GC port {i+1}\n"
                                       "classic: seed 42 game 1 fight 1/7 stage 28 pair 2 20 level 1 hearts 2\n")
                        os.utime(log, (100+i, 100+i))
                        (folder / "port.log").write_text("secret engine text")
                        if filename != "output":
                            (folder / "output").write_text("unrelated stdout")
                        with patch.object(diagnostics.sys, "platform", platform):
                            status, body = await asyncio.to_thread(post)
                        self.assertEqual(status, 200, body)
                        self.assertTrue(body["ok"] and body["summary"])
                        expected = (root.parent if platform == "win32" else root / "dist") / "Last-Heart-Report.txt"
                        self.assertEqual(Path(body["path"]), expected)
                        report = expected.read_text()
                        self.assertIn(f"GC port {i+1}", report)
                        self.assertIn("Classic 1", report)
                        self.assertNotIn("secret", report.lower())
                        self.assertNotIn("private", report)
                        self.assertNotIn(str(root), report)
            finally:
                await server.stop()

        asyncio.run(run())

    def test_replays_open_in_platform_file_manager_or_show_manual_path(self):
        from launcher import server
        root = Path(self.tmp.name) / "App"
        folder = root / ".local/arena"
        with patch.object(server, "ROOT", root), patch.object(server.os, "startfile", create=True) as start, \
                patch.object(server.subprocess, "Popen") as spawn:
            for platform, opener in (("win32", None), ("darwin", "open"), ("linux", "xdg-open")):
                with patch.object(server.sys, "platform", platform):
                    result = server.open_replays()
                self.assertTrue(folder.is_dir())
                self.assertTrue(result["ok"])
                self.assertEqual(result["path"], str(folder))
                if opener:
                    self.assertEqual(spawn.call_args.args[0], [opener, str(folder)])
                else:
                    start.assert_called_once_with(str(folder))
                    spawn.assert_not_called()
            spawn.side_effect = start.side_effect = OSError("blocked")
            result = server.open_replays()
            self.assertFalse(result["ok"])
            self.assertIn(str(folder), result["message"])

    def test_player_guide_platforms_and_search_order(self):
        from launcher import server
        root = Path(self.tmp.name) / "App"
        (root / "dist").mkdir(parents=True)
        name = "The_Last_Heart_Player_Guide.pdf"
        with patch.object(server, "ROOT", root), patch.object(server.os, "startfile", create=True) as start, \
                patch.object(server.subprocess, "Popen") as spawn:
            for folder, platform, opener in ((root.parent, "win32", None), (root, "darwin", "open"),
                                             (root / "dist", "linux", "xdg-open")):
                path = folder / name
                path.touch()
                with patch.object(server.sys, "platform", platform):
                    result = server.open_guide()
                self.assertTrue(result["ok"])
                self.assertEqual(result["path"], str(path))
                if opener:
                    self.assertEqual(spawn.call_args.args[0], [opener, str(path)])
                else:
                    start.assert_called_once_with(str(path))
                    spawn.assert_not_called()
            spawn.side_effect = FileNotFoundError("xdg-open unavailable")
            with patch.object(server.sys, "platform", "linux"):
                result = server.open_guide()
            self.assertFalse(result["ok"])
            self.assertIn(str(path), result["message"])

    def test_local_http_server_security_and_api(self):
        from launcher.server import LauncherServer

        async def run():
            ctrl = self._make_controller("srv", models=1, game_launcher=None)
            root = Path(self.tmp.name) / "App"
            server = LauncherServer(ctrl, port=0, records_root=root / ".local")
            await server.start()
            try:
                base = server.url

                # 1) Missing token rejected with 403
                def fetch(url, headers=None, data=None):
                    req = urllib.request.Request(url, headers=headers or {}, data=data)
                    try:
                        with urllib.request.urlopen(req, timeout=5) as r:
                            return r.status, r.read().decode("utf-8")
                    except urllib.error.HTTPError as e:
                        return e.code, e.read().decode("utf-8")

                status, _ = await asyncio.to_thread(fetch, f"{base}/api/state")
                self.assertEqual(status, 403)

                # 2) Foreign Origin rejected with 403
                status, _ = await asyncio.to_thread(
                    fetch,
                    f"{base}/api/state",
                    {"X-Launcher-Token": server.token, "Origin": "https://evil.example"},
                )
                self.assertEqual(status, 403)

                # 3) Entry HTML loads with valid token
                status, html = await asyncio.to_thread(fetch, server.entry_url)
                self.assertEqual(status, 200)
                self.assertIn("THE LAST HEART", html)

                # 4) Valid API state & config update
                status, raw = await asyncio.to_thread(
                    fetch, f"{base}/api/state", {"X-Launcher-Token": server.token}
                )
                self.assertEqual(status, 200)
                state = json.loads(raw)
                self.assertEqual(state["view"], "home")

                status, raw = await asyncio.to_thread(
                    fetch,
                    f"{base}/api/config",
                    {"X-Launcher-Token": server.token, "Content-Type": "application/json"},
                    json.dumps({"patch": {"mode": "roguelike", "difficulty": "hard"}}).encode("utf-8"),
                )
                self.assertEqual(status, 200)
                updated = json.loads(raw)
                self.assertEqual(updated["config"]["mode"], "roguelike")
                self.assertEqual(updated["config"]["difficulty"], "hard")

                async def running_game(**kwargs):
                    await asyncio.Event().wait()

                ctrl._game_launcher = running_game
                await ctrl.open_local("solo")

                async def post(action, body=None, expected=200):
                    status, raw = await asyncio.to_thread(
                        fetch, f"{base}/api/{action}", {"X-Launcher-Token": server.token},
                        json.dumps(body or {}).encode())
                    self.assertEqual(status, expected, raw)
                    return json.loads(raw)

                from launcher.config import load_prefs
                from launcher.modes import decode_run_code
                from launcher import server as api
                import records
                with patch.object(api, "ROOT", root), patch.object(api.subprocess, "Popen") as spawn, \
                        patch.object(api.os, "startfile", create=True) as start:
                    async def career():
                        status, raw = await asyncio.to_thread(fetch, f"{base}/api/records",
                                                              {"X-Launcher-Token": server.token})
                        self.assertEqual(status, 200, raw)
                        return json.loads(raw)

                    self.assertEqual((await career())["clearWall"]["clearedCount"], 0)
                    room = root / ".local/arena/play.test"
                    room.mkdir(parents=True)
                    records.register(root / ".local", room, "7-easy-42", "native")
                    (room / "campaign.log").write_text("record: v1 1 1 42 1 7 2 1 3 0 0 0 0 0 0\n")
                    self.assertTrue((await career())["medals"][0]["earned"])
                    self.assertEqual((await career())["totals"]["fights"], 1)
                    guest = root / ".local/arena/play.guest"
                    (guest / "1").mkdir(parents=True)
                    records.register(root / ".local", guest, "7-easy-42-curated-vanilla-off-shuffle-off-elite-adventure", "guest")
                    (guest / "1/output").write_text("record: v10 1 1 42 1 7 2 0 3 0 0 0 0 1 0 0 2 0 0 0 15 -1 -1 0 1 1 0\n")
                    data = await career()
                    self.assertEqual(data["byMode"]["adventure"]["wins"], 1)
                    self.assertEqual(data["recentRuns"][0]["config"]["mode"], "adventure")
                    self.assertEqual(data["roguelikeBuilds"], [])
                    self.assertEqual(data["latestRunCard"], data["recentRuns"][0]["runCard"])
                    self.assertIn("Seed 42", data["recentRuns"][0]["cardText"])
                    self.assertEqual(len(data["medals"]), 9)
                    missing = await post("open-guide")
                    self.assertFalse(missing["ok"])
                    self.assertIn("not found", missing["message"])
                    spawn.assert_not_called()
                    start.assert_not_called()
                    guide = root / "The_Last_Heart_Player_Guide.pdf"
                    guide.touch()
                    opened = await post("open-guide")
                    self.assertTrue(opened["ok"])
                    self.assertEqual(opened["path"], str(guide))
                    self.assertEqual(spawn.call_count + start.call_count, 1)
                    self.assertTrue((await post("open-replays"))["ok"])
                    await post("sky", {"sky": 2}, 400)
                    self.assertEqual((await post("sky", {"sky": 1}))["sky"]["current"], 1)
                    self.assertEqual((await career())["sky"]["current"], 1)
                self.assertTrue(state["prefs"]["chimes"])
                self.assertEqual(state["prefs"]["volume"], 35)
                self.assertEqual((await post("prefs", {"volume": 120}))["prefs"]["volume"], 100)
                await post("prefs", {"chimes": False})
                self.assertEqual(load_prefs(Path(self.tmp.name) / "srv.json")["volume"], 100)
                self.assertFalse(load_prefs(Path(self.tmp.name) / "srv.json")["chimes"])
                code = (await post("run-code/copy"))["code"]
                self.assertEqual(decode_run_code(code), ctrl.config)
                self.assertNotEqual(ctrl.config["seed"], "random")
                self.assertIn("Daily Challenge", (await post("daily"))["lastRunNote"])
                self.assertIn("Boss Rush", (await post("boss-rush"))["lastRunNote"])
                self.assertEqual((await post("run-code", {"code": code}))["config"], decode_run_code(code))
                await post("run-code", {"code": []}, 400)

                await post("preset", {"id": []}, 400)
                for slot in (-1, 3, True, 1.5, None):
                    await post("favorite", {"slot": slot, "action": "save"}, 400)
                party = (await post("preset", {"id": "launch_party"}))["config"]
                saved = await post("favorite", {"slot": 2, "action": "save"})
                self.assertEqual(saved["favorites"][2]["name"], "All-Star · 7 · Normal")
                await post("preset", {"id": "ironman_pro"})
                await post("favorite", {"slot": 0, "action": "save", "name": " Tough "})
                await post("favorite", {"slot": 0, "action": "delete"})
                self.assertEqual((await post("favorite", {"slot": 2, "action": "load"}))["config"], party)
                await post("favorite", {"slot": 0, "action": "load"}, 400)
                await post("favorite", {"slot": 1, "action": "bad"}, 400)
                await post("disconnect")
                for invalid in (None, [], {}, {"seed": "random"}, {"seed": 2**32}):
                    await post("load-seed", {"config": invalid}, 400)
                self.assertEqual(ctrl.view, "home")
                loaded = await post("load-seed", {"config": dict(party, seed=0)})
                self.assertEqual((loaded["view"], loaded["playKind"], loaded["config"]["seed"]),
                                 ("lobby", "solo", "0"))
                await ctrl.launch_run()
                await post("load-seed", {"config": dict(party, seed="42")}, 400)
                await post("run-code", {"code": code}, 400)
                await post("daily", expected=400)
                await post("boss-rush", expected=400)
                endpoint = f"{base}/api/return-to-lobby"
                status, _ = await asyncio.to_thread(fetch, endpoint, {}, b"{}")
                self.assertEqual(status, 403)
                self.assertTrue(ctrl.launch_in_progress)
                status, raw = await asyncio.to_thread(fetch, endpoint, {"X-Launcher-Token": server.token}, b"{}")
                self.assertEqual(status, 200)
                self.assertEqual(json.loads(raw)["view"], "lobby")
                self.assertFalse(ctrl.launch_in_progress)
            finally:
                await server.stop()

        asyncio.run(run())


@unittest.skipUnless(HAS_AIORTC, "requires the remote environment")
class LaunchRouting(unittest.IsolatedAsyncioTestCase):
    def test_invitation_defaults(self):
        import os
        from unittest.mock import patch
        from native.play import host_team_select
        with patch.dict(os.environ, {}, clear=True):
            self.assertTrue(host_team_select("7-easy-42", False))
            self.assertFalse(host_team_select("7-easy-42", True))
            self.assertFalse(host_team_select(None, False))
            os.environ["SELECT"] = "grid"
            self.assertFalse(host_team_select("7-easy-42", False))

    async def test_return_during_spawn_waits_for_child_and_reaps_it(self):
        from launcher import session
        from unittest.mock import Mock, patch
        spawning, release, terminated = asyncio.Event(), asyncio.Event(), asyncio.Event()
        proc = Mock(returncode=None)
        proc.terminate.side_effect = terminated.set
        proc.wait = terminated.wait

        async def spawn(*args, **kwargs):
            spawning.set()
            await release.wait()
            return proc

        with tempfile.TemporaryDirectory() as tmp, patch.object(session, "check_environment", return_value={"models": 0}), \
                patch.object(session.asyncio, "create_subprocess_exec", spawn):
            app = session.LauncherController(prefs_path=Path(tmp) / "prefs.json")
            app._require_ready_disc = AsyncMock()
            await app.open_local("solo")
            await app.launch_run()
            await asyncio.wait_for(spawning.wait(), 2)
            returning = asyncio.create_task(app.return_to_lobby())
            await asyncio.sleep(0)
            self.assertTrue(app.launch_in_progress)
            release.set()
            await asyncio.wait_for(returning, 2)
            proc.terminate.assert_called_once()
            self.assertIsNone(app._game_proc)
            self.assertEqual(app.view, "lobby")

    async def test_isolated_gameplay_registration_and_sky(self):
        import records
        from native import windows
        with tempfile.TemporaryDirectory() as tmp, patch.object(windows, "ROOT", Path(tmp)), \
                patch.object(windows, "_spawn", new_callable=AsyncMock) as spawn:
            install = Path(tmp)
            data = install / "isolated data"
            normal = install / ".local/records"
            normal.mkdir(parents=True)
            (normal / "sky").write_bytes(b"3")
            spec = to_classic_spec(dict(default_config("bossrush"), seed="42"), mutual_models=0)
            for solo in (False, True):
                folder = install / str(solo)
                folder.mkdir()
                commands = windows.local_commands(folder, install/"disc.iso", spec, solo=solo, rule_preset="bossrush")
                for _, settings in commands:
                    self.assertEqual(settings["COOP_RULE_PRESET"], "bossrush")
                    self.assertEqual(settings["COOP_CLASSIC"], spec)
            _, room = await windows.launch(install/"disc.iso", 0, False, spec, records_root=data)
            self.assertEqual(room.parent, data/"arena")
            self.assertTrue((room/"career").is_file())
            self.assertEqual(spawn.call_args.args[2]["COOP_SKY"], str(data/"records/sky"))
            (room/"campaign.log").write_text("record: v1 1 1 42 1 7 2 1 3 0 0 0 0 0 0\n")
            records.set_sky(data, 1)
            await windows.launch(install/"disc.iso", 0, False, spec, records_root=data)
            self.assertIn("1 win", spawn.call_args.args[2]["COOP_BEST"])

            # Exercise play.sh through registration with a stand-in sandbox and no game.
            (install/"tools/arena").mkdir(parents=True)
            shutil.copy("tools/records.py", install/"tools")
            for name in ("native", "arena_friend.py", "arena_replay.py"):
                (install/"tools"/name).symlink_to(Path("tools", name).resolve())
            play = install/"tools/arena/play.sh"
            shutil.copy("tools/arena/play.sh", play)
            for name in ("host/port/linux/full/melee_source", "arena/MeleeUnlocked-1.0.70/melee_game.so"):
                file = install/".local"/name
                file.parent.mkdir(parents=True)
                file.touch(mode=0o700)
            wrapper = install/"bwrap"
            wrapper.write_text('#!/bin/sh\nprintf "%s\\n" "$@"\n')
            wrapper.chmod(0o700)
            env = dict(HOME=tmp, DISPLAY=":0", PATH=tmp+os.pathsep+os.environ["PATH"],
                       LAST_HEART_RECORDS_ROOT=str(data), COOP_RULE_PRESET="bossrush")
            output = await asyncio.to_thread(subprocess.check_output, ["bash", play, wrapper, "--solo", spec],
                                             env=env, text=True)
            self.assertIn("COOP_RULE_PRESET\nbossrush\n", output)
            self.assertIn(str(data/"records/sky"), output.splitlines())
            self.assertIn("1 win", output)
            self.assertEqual(len(list((data/"arena").glob("play.*/career"))), 3)
            self.assertEqual(list(normal.iterdir()), [normal/"sky"])
            self.assertEqual((normal/"sky").read_bytes(), b"3")

    async def test_windows_local_modes_and_return(self):
        from launcher import session
        from native import windows
        from unittest.mock import AsyncMock, patch
        with tempfile.TemporaryDirectory() as tmp, patch.object(session, "check_environment", return_value={"models": 2}), \
                patch.object(session.sys, "platform", "win32"), \
                patch.object(windows, "launch_local", new_callable=AsyncMock) as launch:
            app = session.LauncherController(prefs_path=Path(tmp)/"prefs.json", records_root=Path(tmp))
            app.prefs.update(disc=str(Path(tmp)/"disc.iso"), fullscreen=True, volume=68)
            app.config.update(partner=0, partner_mode="pro", partner_level="pro", mode="doubles", roster="doubles",
                              walk=True, special="off", twists=["metal"])
            spec = "7-easy-42-curated-pro+"
            launch.side_effect = [85, 86, 0]
            await app._run_local_game(spec=spec, practice_fight=3)
            self.assertEqual([call.kwargs["team"] for call in launch.await_args_list], [True, True, False])
            launch.assert_awaited_with(Path(tmp).resolve()/"disc.iso", spec, solo=True, walk=True, team=False,
                                       fullscreen=True, practice_fight=3, partner=0, partner_mode="pro", partner_level="pro",
                                       rule_preset="doubles", rule_mask=2, from_launcher=True, bosses=False, heavy_ok=False,
                                       pro_pack=2, volume=68, records_root=Path(tmp))
            launch.side_effect = None
            launch.return_value = 0
            app.env["models"] = 1
            await app._run_local_game(spec="7-easy-42")
            self.assertEqual(launch.call_args.kwargs["partner_level"], 7)
            with self.assertRaisesRegex(ValueError, "unavailable"):
                await app._run_local_game(spec=spec)

            started, reaped = asyncio.Event(), asyncio.Event()
            async def play(*args, **kwargs):
                started.set()
                try:
                    await asyncio.Future()
                finally:
                    reaped.set()
            launch.side_effect = play
            app._require_ready_disc = AsyncMock()
            await app.open_local("couch")
            app.config.update(mode="adventure", roster="grid")
            with self.assertRaisesRegex(ValueError, "practice"):
                await app.launch_run(practice_fight=1)
            self.assertFalse(app.launch_in_progress)
            await app.launch_run()
            await asyncio.wait_for(started.wait(), 2)
            self.assertEqual(launch.call_args.kwargs["volume"], 68)
            self.assertFalse(launch.call_args.kwargs["solo"])
            self.assertFalse(launch.call_args.kwargs["team"])
            self.assertEqual(launch.call_args.kwargs["practice_fight"], 0)
            await asyncio.wait_for(app.return_to_lobby(), 2)
            self.assertTrue(reaped.is_set())
            self.assertIsNone(app._local_task)
            self.assertEqual(app.view, "lobby")

    async def test_windows_online_volume_is_local_to_each_seat(self):
        from launcher import session
        from native import windows
        with tempfile.TemporaryDirectory() as tmp, patch.object(session, "check_environment", return_value={"models": 1}), \
                patch.object(session.sys, "platform", "win32"), patch.object(session.pro_ai, "ready"), \
                patch.object(session.LauncherController, "_bind_windows_relay"), patch.object(windows, "launch") as launch:
            app = session.LauncherController(prefs_path=Path(tmp) / "prefs.json", records_root=Path(tmp))
            for seat, kind, volume in ((0, "host", 0), (1, "join", 89)):
                app.play_kind = kind
                app.prefs["volume"] = volume
                await app._start_online_game(gen=2, spec="7-easy-42", walk=True, team=True)
                self.assertEqual(launch.call_args.kwargs["records_root"], Path(tmp))
                self.assertEqual(launch.call_args.args[1], seat)
                self.assertEqual(launch.call_args.kwargs["volume"], volume)

    async def test_solo_career_and_launch_routing(self):
        import records
        from launcher import session
        from launcher.modes import decode_run_code
        from native import windows
        with tempfile.TemporaryDirectory() as tmp, patch.object(session, "check_environment", return_value={"models": 1}), \
                patch.object(session.asyncio, "create_subprocess_exec", new_callable=AsyncMock) as spawn, \
                patch.object(windows, "launch_local", new_callable=AsyncMock, return_value=0) as launch:
            app = session.LauncherController(prefs_path=Path(tmp)/"prefs.json", records_root=Path(tmp))
            # Loading a recorded Couch ('local') run from Home or True Solo routes to Couch
            # and preserves dormant True Solo settings rather than switching Solo to Pro.
            local_rec = records._recent_run("local", [records.parse_record(b"record: v1 1 1 42 1 7 2 0 2 0 0 0 0 0 0")])
            await app.disconnect()
            couch_state = await app.load_seed(local_rec["config"], recorded_mode=local_rec["mode"])
            self.assertEqual((couch_state["view"], couch_state["playKind"], app.config["partner_mode"]),
                             ("lobby", "couch", "none"))
            await app.open_local("solo")
            await app.load_seed(local_rec["config"], recorded_mode=local_rec["mode"])
            self.assertEqual((app.play_kind, app.config["partner_mode"], app.config["solo_scaling"]),
                             ("couch", "none", "1v1"))

            for fmt, pro, mode in ((1, 0, "none"), (2, 0, "none"), (0, 0, "cpu"), (0, 1, "pro")):
                f = records.parse_record(b"record: v1 1 1 42 1 7 1 0 2 0 0 0 0 0 0")
                run = records._recent_run("solo", [f._replace(solo_format=fmt, pro_partner=pro)])
                await app.disconnect()
                state = await app.load_seed(run["config"])
                self.assertEqual((state["view"], state["playKind"], app.config["partner_mode"]), ("lobby", "solo", mode))
                self.assertEqual(decode_run_code((await app.copy_run_code())["code"]), app.config)
                await app.open_local("couch")
                if fmt:
                    with self.assertRaisesRegex(ValueError, "Solo Run"):
                        await app.apply_run_code(run["runCard"]["runCode"])
                await app.load_seed(run["config"], recorded_mode=run["mode"])
                self.assertEqual(app.play_kind, "solo")
                await app.apply_run_code(run["runCard"]["runCode"])
                await app.apply_preset("boss_rush")
                self.assertEqual(app.config["partner_mode"], mode)
                with patch.object(app, "_begin_game") as begin:
                    await app.launch_run()
                spec = begin.call_args.args[0]
                self.assertEqual(len(spec.split("-")), 15 if fmt else 14)
                if fmt:
                    self.assertEqual(spec.split("-")[-1], "1v1" if fmt == 1 else "outnumbered")
                await app._run_local_game(spec=spec)
                env = spawn.call_args.kwargs["env"]
                self.assertEqual((env["SELECT"], env["PARTNER"]), ("grid" if fmt else "doubles", mode))
                self.assertEqual(spawn.call_args.args[-1], spec if fmt else "20/7")
                with patch.object(session.sys, "platform", "win32"):
                    await app._run_local_game(spec=spec)
                self.assertEqual(launch.call_args.kwargs["team"], not fmt)
                self.assertEqual(launch.call_args.kwargs["partner_mode"], mode)
                await app.open_local("couch")
                with patch.object(app, "_begin_game") as begin:
                    await app.launch_run()
                couch = begin.call_args.args[0]
                self.assertEqual(len(couch.split("-")), 14)
                with patch.dict(os.environ, PARTNER="pro"):
                    await app._run_local_game(spec=couch)
                self.assertNotIn("PARTNER", spawn.call_args.kwargs["env"])
                self.assertEqual(spawn.call_args.args[-2:], ("", couch))
                with patch.object(session.sys, "platform", "win32"):
                    await app._run_local_game(spec=couch)
                self.assertFalse(launch.call_args.kwargs["solo"])
                self.assertTrue(launch.call_args.kwargs["team"])

    async def test_subprocess_selection_and_solo_partner(self):
        from launcher import session
        from unittest.mock import AsyncMock, patch
        with tempfile.TemporaryDirectory() as tmp, patch.object(session, "check_environment", return_value={"models": 1}), \
                patch.object(session.asyncio, "create_subprocess_exec", new_callable=AsyncMock) as spawn:
            app = session.LauncherController(prefs_path=Path(tmp) / "prefs.json", records_root=Path(tmp))
            app.prefs["volume"] = 81
            for fighter, pack, level, source in ((17, 1, "pro", "pro"), (19, 2, "pro", "pro"),
                                                 (19, 1, "pro", "cpu"), (2, 0, "pro", "cpu"),
                                                 (5, 2, "pro", "cpu"), (5, 1, 9, "cpu")):
                app.env["models"] = pack
                app.config.update(partner=fighter, partner_mode="pro" if level == "pro" else "cpu", partner_level=level)
                await app._run_local_game(spec="7-easy-42", practice_fight=3)
                self.assertEqual(spawn.call_args.args[-2:], ("3", f"{fighter}/{7 if level == 'pro' else level}"))
                env = spawn.call_args.kwargs["env"]
                self.assertEqual(env["LAST_HEART_RECORDS_ROOT"], tmp)
                self.assertEqual(env["COOP_VOLUME"], "81")
                self.assertEqual((env["SELECT"], env["PARTNER"]), ("doubles", source))
            app.play_kind = "couch"
            app.config.update(roster="grid", mode="doubles", special="off", twists=["metal"])
            await app._run_local_game(spec="7-easy-42")
            self.assertEqual(spawn.call_args.kwargs["env"]["SELECT"], "grid")
            self.assertEqual(spawn.call_args.kwargs["env"]["COOP_RULE_PRESET"], "doubles")
            self.assertEqual(spawn.call_args.kwargs["env"]["COOP_RULE_MASK"], "2")
            self.assertEqual(spawn.call_args.kwargs["env"]["COOP_VOLUME"], "81")
            spawn.return_value.stdout.readline.return_value = b"Local co-op logs: /tmp/test\n"
            app.prefs["volume"] = 0
            for team in (False, True):
                app.play_kind = "join" if team else "host"
                with patch.object(app, "_send_lobby"):
                    await app._start_online_game(gen=2, spec="7-easy-42", walk=True, team=team)
                self.assertEqual(spawn.call_args.kwargs["env"]["SELECT"], "doubles" if team else "grid")
                self.assertEqual(spawn.call_args.kwargs["env"]["LAST_HEART_RECORDS_ROOT"], tmp)
                self.assertEqual(spawn.call_args.kwargs["env"]["COOP_NATIVE_SEAT"], "1" if team else "0")
                self.assertEqual(spawn.call_args.kwargs["env"]["COOP_VOLUME"], "0")
                await app._stop_game_process()


if __name__ == "__main__":
    unittest.main()
