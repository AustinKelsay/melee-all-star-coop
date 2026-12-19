"""Offline model installation tests use a tiny local archive and no game data."""
import hashlib
from io import BytesIO
import json
import os
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch
import zipfile

from native import pro_ai


def digest(data):
    return hashlib.sha256(data).hexdigest()


class PolicyReplay(unittest.TestCase):
    def test_heal_undo_matches_actual_damage_and_allows_a_clean_opener(self):
        from pro_replay import check_undo
        def trace(opening, restore):
            return (f"sanctuary: HUD P1 {opening}\n"
                    "sanctuary: votes 1 0 frame 3\nsanctuary: votes 1 1 frame 60\n"
                    + ("sanctuary: HUD P1 0\n" if opening else "")
                    + "sanctuary: votes 0 1 frame 124\n"
                    + (f"sanctuary: HUD P1 {restore}\n" if restore else "")
                    + "sanctuary: votes 1 1 frame 140\n"
                    + ("sanctuary: HUD P1 0\n" if opening else ""))
        for damage in (0,3,5,56,100):
            check_undo(trace(damage,damage),damage)
        for bad in (trace(3,5),trace(3,30),trace(3,0),
                    trace(3,3).replace("votes 0 1","votes 0 0"),
                    trace(3,3).replace("votes 1 0","HUD P1 0\nsanctuary: votes 1 0")):
            with self.assertRaises(ValueError):
                check_undo(bad,3)
        with self.assertRaises(ValueError):
            check_undo(trace(0,5),0)

    def test_check_live_forms_keeps_partner_and_rival_distinct(self):
        from arena_replay import State
        from pro_replay import check_forms
        def match(first,second):
            return {(f,p):State(k,14,0,0,1,0,1) for p,row in [(1,first),(2,second)] for f,k in enumerate(row)}
        states = match([7]*50+[19]*36+[7]*30,[17]*116)
        self.assertEqual(check_forms(states,1,"sheik"),36)
        self.assertEqual(check_forms(states,2,"luigi"),0)
        for bad in ([7,17,7],[19]*60,[7]+[19]*300+[7]):
            with self.assertRaises(ValueError):
                check_forms(match(bad,[17]),1,"sheik")
        with self.assertRaises(ValueError):
            check_forms(states,1,"luigi")

    def test_rival_sheik_warms_up_again_only_when_her_own_form_changes(self):
        from arena_replay import State
        from pro_replay import rival_targets
        states = {(f,p):State(k,14,0,0,1,0,1) for p,seq in
                  [(2,[7,7,7,7]),(3,[7,19,7,7])] for f,k in enumerate(seq)}
        self.assertEqual(rival_targets(states,3,[0,2,3]), [0,3])
        self.assertEqual(rival_targets(states,2,[0,2,3]), [0,2,3])
        # A gap or a target's transformation cannot excuse missing decisions.
        del states[1,3]
        self.assertEqual(rival_targets(states,3,[0,2,3]), [0,2,3])

    def test_continuous_switch_preserves_decisions_only_on_its_own_port(self):
        from pro_replay import check_switches
        a = "pro ai: P3 keeping queued inputs at frame 105\n"
        b = "pro ai: P4 keeping queued inputs at frame 120\n"
        check_switches(a+b,2,[0,105])
        check_switches(a+b,3,[0,120])
        check_switches("",2,[0])
        for broken in (b,a+a+b,a.replace("105","0")):
            with self.assertRaisesRegex(ValueError, "queued"):
                check_switches(broken,2,[0,105])

    def test_a_post_ko_restart_cannot_hide_an_active_controller_gap(self):
        from arena_replay import State
        from pro_replay import check_switches, inactive_frames

        def state(stocks):
            return State(17,14,0,0,1,0,stocks)
        # P4 loses its only stock. P3 continues to the end of the fight.
        states={(f,2):state(1) for f in range(10)}
        states.update({(f,3):state(int(f<3)) for f in range(5)})
        pads={k:(0,)*6 for k in states}
        ends={9:8}
        def check(view=states,controls=pads,marks=ends):
            ignored=inactive_frames(view,controls,marks,3)
            check_switches("",3,[0,7],inactive=ignored)
        check()
        tail=inactive_frames(states,pads,ends,3)
        self.assertEqual(list(tail),[5,6,7,8])
        self.assertFalse(inactive_frames(states,pads,ends,2))
        with self.assertRaisesRegex(ValueError,"start"):
            check_switches("",3,[7],inactive=tail)
        # An actual target switch, even on the last recorded input, still needs its queue.
        for frame in (1,4,9,10):
            with self.assertRaisesRegex(ValueError,"queued"):
                check_switches("",3,[0,frame,7],inactive=tail)
        check_switches("pro ai: P4 keeping queued inputs at frame 2",3,[0,2,7],inactive=tail)
        for bad in (dict(view={**states,(4,3):state(1)}),
                    dict(view={k:v for k,v in states.items() if k!=(3,3)}),
                    dict(controls={k:v for k,v in pads.items() if k!=(2,3)}),
                    dict(controls={**pads,(7,3):(0,)*6}),
                    dict(marks={}),dict(marks={9:6})):
            with self.assertRaisesRegex(ValueError,"queued"):
                check(**bad)

    def test_retarget_windows_exclude_startup_other_ports_and_the_final_partial_window(self):
        from pro_replay import retarget_inputs
        pads={(frame,port):(0,)*6 for frame in range(200) for port in (2,3)}
        pads[41,3]=(1,)*6
        pads[42,2]=(1,)*6
        pads[61,2]=(1,)*6
        self.assertEqual(retarget_inputs(pads,2,[0,40,70,186]),(0,2))
        pads[43,2]=(0,1,0,0,0,0)
        self.assertEqual(retarget_inputs(pads,2,[0,40,70,186]),(1,2))

    def test_idle_measure_uses_playable_frames_on_just_the_recorded_port(self):
        from arena_replay import State
        from pro_replay import idle_frames
        states={}
        for frame, action in enumerate((14,14,14,20,14,14,14,0),-1):
            states[frame,2]=State(1,action,0,0,1,0,int(action!=0))
            states[frame,3]=State(22,20,0,0,1,0,1)
        self.assertEqual(idle_frames(states,2),(5,6,3))
        self.assertEqual(idle_frames(states,3),(0,7,0))


class OfflineModels(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.base = Path(tmp.name)
        self.archive = self.base / "models.zip"
        self.runtime = self.base / "runtime"
        self.runtime.write_bytes(b"linux")
        self.install = self.base / "verified"
        model = b"fixture"
        entries = [dict(file=name, sha256=digest(model), size=len(model),
                        source=("https://huggingface.co/vladfi/phillip-models/resolve/efc56850da0c1f1313bea968b10533cd3b22c652/"
                                if "d21_v6.2" in name else pro_ai.PHILLIP_D18 if name in pro_ai.BOSS_PLUS_MODELS
                                else "https://github.com/hero88go/melee-unlocked/releases/download/content-1/")+name)
                   for name in (*pro_ai.BUNDLED, *pro_ai.EXTRA, *pro_ai.BOSS_MODELS, *pro_ai.BOSS_PLUS_MODELS, "extra.onnx")]
        catalog = json.dumps(dict(models=entries)).encode()
        with zipfile.ZipFile(self.archive, "w") as z:
            z.writestr(pro_ai.RELEASE + "/ProAI/catalog.json", catalog)
            for name in pro_ai.BUNDLED:
                z.writestr(pro_ai.RELEASE + "/ProAI/" + name, model)
        checks = patch.multiple(pro_ai, LINUX=digest(b"linux"), DLL=digest(b"windows"),
                                CATALOG=digest(catalog), WINDOWS=digest(self.archive.read_bytes()))
        checks.start()
        self.addCleanup(checks.stop)

    def test_boss_plus_is_independently_verified_and_never_duplicates_core(self):
        pro_ai.prepare(self.install, self.archive, self.runtime)
        full = self.base / "full"
        names = pro_ai.BOSS_PLUS_MODELS
        self.assertEqual(len(names), 36)
        self.assertEqual(len(set(names + pro_ai.BOSS_MODELS)), 43)
        events = []
        with patch("urllib.request.urlopen", side_effect=lambda *a, **kw: BytesIO(b"fixture")) as get:
            pro_ai.install_bosses_plus(self.install, None, full, progress=events.append)
            self.assertEqual([c.args[0] for c in get.call_args_list], [pro_ai.PHILLIP_D18+n for n in names])
        self.assertEqual(events[-1]["totalBytes"], 7 * len(names))
        self.assertTrue(pro_ai.boss_plus_ready(full))
        self.assertFalse(pro_ai.boss_ready(full))
        with patch("urllib.request.urlopen", return_value=BytesIO(b"corrupt")), self.assertRaises(ValueError):
            pro_ai.install_bosses_plus(self.install, None, full, progress=events.append)
        self.assertTrue(pro_ai.boss_plus_ready(full))
        (full/"ProAI"/names[-1]).write_bytes(b"corrupt")
        self.assertFalse(pro_ai.boss_plus_ready(full))

    def test_bench_uses_verified_runtime_and_strict_frame_budget(self):
        pro_ai.prepare(self.install, self.archive, self.runtime)
        (self.install/"onnxruntime.dll").write_bytes(b"windows")
        self.enterContext(patch.object(pro_ai, "VERIFY_CACHE", self.base/"cache.json"))
        self.enterContext(patch.object(pro_ai, "LOCAL", self.base/".local"))
        (self.base/"host.exe").write_bytes(b"updated host")
        core = self.base/"core"
        for name in pro_ai.BOSS_MODELS:
            (self.base/name).write_bytes(b"fixture")
        pro_ai.install_bosses(self.install, self.base, core)
        for output, safe in (("9.99 13.99", True), ("10 12", False), ("5 14", False), ("nan 1", None)):
            def run(cmd, cwd, env, **kw):
                self.assertEqual(cmd[-1], "--bench-pro-ai")
                self.assertEqual(cmd[0].read_bytes(), b"updated host")
                self.assertEqual((cwd/"onnxruntime.dll").read_bytes(), b"windows")
                self.assertEqual(env["MELEE_PRO_AI_BOSS_DIR"], str(core/"ProAI"))
                (cwd/"ai-bench.txt").write_text(output)
            with patch.object(pro_ai.subprocess, "run", side_effect=run):
                if safe is None:
                    with self.assertRaises(ValueError):
                        pro_ai.benchmark_pro_ai(self.install, windows=True, bosses=core)
                else:
                    result = pro_ai.benchmark_pro_ai(self.install, windows=True, bosses=core)
                    self.assertIs(result["heavySafe"], safe)

    def test_boss_pack_is_atomic_isolated_and_pinned(self):
        pro_ai.prepare(self.install, self.archive, self.runtime)
        pack = self.base / "Bosses"
        plus = self.base / "Plus"
        events = []
        self.assertEqual(len(set(pro_ai.BOSS_MODELS)), 7)
        with patch("urllib.request.urlopen", side_effect=lambda *a, **kw: BytesIO(b"fixture")) as get:
            pro_ai.prepare_plus(self.install, None, plus)
            get.reset_mock()
            pro_ai.install_bosses(self.install, None, pack, progress=events.append)
            self.assertEqual([c.args[0].split("/")[-1] for c in get.call_args_list], list(pro_ai.BOSS_MODELS))
            self.assertTrue(get.call_args_list[0].args[0].startswith("https://huggingface.co/"))
        self.assertEqual({p.name for p in (pack/"ProAI").iterdir()}, {"catalog.json", *pro_ai.BOSS_MODELS})
        self.assertEqual(events[-1]["totalBytes"], 49)
        self.assertEqual(events[-1]["percent"], 100)
        self.assertTrue(all(e["percent"] < 100 for e in events[:-1]))
        self.assertEqual(sum(e["stage"]=="verifying" for e in events), 7)
        for name in pro_ai.BOSS_MODELS:
            (self.base/name).write_bytes(b"fixture")
        for name in pro_ai.BOSS_MODELS:
            (self.base/name).write_bytes(b"changed")
            with self.assertRaises(ValueError):
                pro_ai.install_bosses(self.install, self.base, pack)
            self.assertTrue(pro_ai.boss_ready(pack))
            (self.base/name).write_bytes(b"fixture")
        (pack/"ProAI"/name).unlink()
        self.assertFalse(pro_ai.boss_ready(pack))
        pro_ai.check(self.install)
        self.assertEqual(pro_ai.ready("", self.install, optional=True, plus=plus), 2)

    def test_cached_launch_reuses_base_and_plus_but_install_rechecks_bytes(self):
        pro_ai.prepare(self.install, self.archive, self.runtime)
        pack = self.base / "optional"
        for name in pro_ai.EXTRA:
            (self.base / name).write_bytes(b"fixture")
        pro_ai.prepare_plus(self.install, self.base, pack)
        self.enterContext(patch.object(pro_ai, "VERIFY_CACHE", self.base / "verify-cache.json"))

        def launch():
            return pro_ai.ready("", self.install, optional=True, plus=pack, cached=True)

        self.assertEqual(launch(), 2)
        with patch("arena_friend.hashlib.sha256", side_effect=AssertionError("rehashed")):
            self.assertEqual(launch(), 2)
        extra = pack / "ProAI" / pro_ai.EXTRA[0]
        extra.write_bytes(b"bad")
        self.assertEqual(launch(), 1)
        runtime = self.install / "libonnxruntime.so"
        stamp = runtime.stat().st_mtime_ns
        runtime.write_bytes(b"wrong")
        os.utime(runtime, ns=(stamp, stamp))
        self.assertEqual(launch(), 1)
        with self.assertRaisesRegex(pro_ai.BaseUnavailable, "libonnxruntime"):
            pro_ai.prepare_plus(self.install, self.base, pack)
        self.assertEqual(pro_ai.ready("", self.install, optional=True, plus=pack), 0)
        os.utime(runtime, ns=(stamp, stamp + 2_000_000_000))
        self.assertEqual(launch(), 0)

    def test_guest_install_distinguishes_missing_base_from_damaged_extra(self):
        guest = self.base / "arena" / pro_ai.RELEASE
        folder = self.base / "Extra Models"
        folder.mkdir()
        for name in pro_ai.EXTRA:
            (folder/name).write_bytes(b"changed")
        install = pro_ai.prepare_plus
        def in_sandbox(base, source, *, windows):
            return install(base, source, self.base/"Plus", windows=windows)
        with patch.object(pro_ai, "LOCAL", self.base), patch("sys.platform", "win32"), \
                patch("sys.argv", ["pro_ai", "--add", str(folder)]), \
                patch.object(pro_ai, "prepare_plus", in_sandbox):
            with self.assertRaisesRegex(SystemExit, "Check.cmd"):
                pro_ai.main()
            pro_ai.prepare(guest, self.archive, self.runtime)
            (guest/"onnxruntime.dll").write_bytes(b"windows")
            with self.assertRaises(SystemExit) as failed:
                pro_ai.main()
            self.assertIn(pro_ai.EXTRA[0], str(failed.exception))
            self.assertIn("Models.cmd", str(failed.exception))
            self.assertNotIn("Check.cmd", str(failed.exception))
            self.assertFalse((self.base/"Plus").exists())

    def test_download_streams_and_preserves_destination_on_interruption_or_bad_hash(self):
        data = b"x" * 150000
        dest = self.base / pro_ai.EXTRA[0]
        entry = dict(source="https://github.com/hero88go/melee-unlocked/releases/download/content-1/" + dest.name,
                     size=len(data), sha256=digest(data))
        dest.write_bytes(b"original")
        before = set(self.base.iterdir())

        def interrupt(event):
            if event["bytes"]:
                raise InterruptedError("stopped")

        for content, callback, failure in ((data, interrupt, InterruptedError), (b"y" * len(data), None, ValueError)):
            with patch("urllib.request.urlopen", return_value=BytesIO(content)), self.assertRaises(failure):
                pro_ai.download(entry, dest, progress=callback)
            self.assertEqual(dest.read_bytes(), b"original")
            self.assertEqual(set(self.base.iterdir()), before)
        events = []
        with patch("urllib.request.urlopen", return_value=BytesIO(data)):
            pro_ai.download(entry, dest, progress=events.append)
        self.assertEqual(dest.read_bytes(), data)
        self.assertEqual([e["bytes"] for e in events if e["stage"] == "downloading" and e["bytes"]],
                         [65536, 131072, len(data)])
        self.assertEqual([e["stage"] for e in events[-2:]], ["verifying", "ready"])

    def test_plus_progress_tracks_bytes_and_only_finishes_after_publish(self):
        class Stream(BytesIO):
            def read(self, size):
                return super().read(min(size, 3))

        pack = self.base / "optional"
        pro_ai.prepare(self.install, self.archive, self.runtime)
        events = []

        def progress(event):
            self.assertEqual(pack.exists(), event["stage"] == "ready")
            events.append(event)

        with patch("urllib.request.urlopen", side_effect=lambda *a, **kw: Stream(b"fixture")):
            pro_ai.prepare_plus(self.install, None, pack, progress=progress)
        self.assertEqual([e["bytes"] for e in events if e["stage"] == "downloading"],
                         [0, 3, 6, 7, 7, 10, 13, 14, 14, 17, 20, 21])
        self.assertEqual([(e["index"], e["fighter"], e["file"]) for e in events if e["stage"] == "verifying"],
                         list(zip((1, 2, 3), ("Luigi", "Sheik", "Captain Falcon"), pro_ai.EXTRA)))
        self.assertTrue(all(e["total"] == 3 and e["totalBytes"] == 21 for e in events))
        self.assertEqual([e["percent"] for e in events], sorted(e["percent"] for e in events))
        self.assertTrue(all(e["percent"] < 100 for e in events[:-1]))
        self.assertEqual((events[-1]["stage"], events[-1]["percent"]), ("ready", 100))
        self.assertEqual(pro_ai.ready("", self.install, optional=True, plus=pack), 2)

        before = set(self.base.iterdir())
        for result, reason in ((b"short", "size"), (b"too long", "size"), (b"changed", "reference"),
                               (OSError("interrupted"), "interrupted")):
            events.clear()
            response = result if isinstance(result, OSError) else Stream(result)
            with patch("urllib.request.urlopen", side_effect=[Stream(b"fixture"), response]), \
                    self.assertRaisesRegex((ValueError, OSError), reason):
                pro_ai.prepare_plus(self.install, None, pack, progress=events.append)
            self.assertNotIn("ready", [e["stage"] for e in events])
            self.assertEqual(set(self.base.iterdir()), before)
            self.assertEqual(pro_ai.ready("", self.install, optional=True, plus=pack), 2)

    def test_explicit_download_uses_only_verified_catalog_entries_and_never_runs_at_launch(self):
        spec="7-easy-33811-curated-adaptive+-off"
        pack=self.base/"optional"
        pro_ai.prepare(self.install,self.archive,self.runtime)
        with patch("urllib.request.urlopen",side_effect=lambda *a,**kw:BytesIO(b"fixture")) as get:
            pro_ai.prepare_plus(self.install,None,pack)
            self.assertEqual([call.args[0] for call in get.call_args_list],[
                "https://github.com/hero88go/melee-unlocked/releases/download/content-1/"+m
                for m in pro_ai.EXTRA])
            get.reset_mock()
            self.assertEqual(pro_ai.ready(spec,self.install,plus=pack),2)
            get.assert_not_called()
        for data in (b"bad",b"changed",b"fixture extra"):
            with patch("urllib.request.urlopen",return_value=BytesIO(data)), self.assertRaises(ValueError):
                pro_ai.prepare_plus(self.install,None,pack)
            self.assertEqual(pro_ai.ready(spec,self.install,plus=pack),2)

    def test_plus_checks_the_same_separate_roster_on_both_platforms(self):
        from native.invite import classic_settings, invite, parse, matching_reply
        base = "7-normal-1-home-adaptive-off"
        self.assertEqual(pro_ai.EXTRA, ("luigi_d18_rapmonster_v1_b50.onnx",
                                        "sheik_d18_jmook_v1_b50.onnx",
                                        "cptfalcon_d21_wizzrobe_v1_b50.onnx"))
        pro_ai.prepare(self.install, self.archive, self.runtime)
        (self.install / "onnxruntime.dll").write_bytes(b"windows")
        pack = self.base / "Plus"
        src = self.base / "untrusted"
        src.mkdir()
        for name in pro_ai.EXTRA:
            (src / name).write_bytes(b"fixture")
        for win,setting in ((False,"pro+"),(True,"adaptive+")):
            rules = classic_settings(base.replace("adaptive",setting))
            self.assertTrue(pro_ai.selected(rules))
            session="v=0\r\nm=application 1 UDP/DTLS/SCTP webrtc-datachannel\r\n"
            host=invite(session,"build",False,False,False,rules,walk=True)
            self.assertEqual(parse(host,"build",False)[3],rules)
            with self.assertRaises(ValueError):
                matching_reply(invite(session,"build",False,False,True,base,walk=True),
                               "build",(False,False,rules,True,False))
            def ready(spec, optional=True):
                return pro_ai.ready(spec,self.install,windows=win,optional=optional,plus=pack)
            self.assertEqual(ready(base),1)
            with self.assertRaisesRegex(ValueError,"Plus"):
                ready(rules)
            pro_ai.prepare_plus(self.install,src,pack,windows=win)
            self.assertEqual(ready(rules,False),2)
            self.assertEqual(ready(base),2)
            self.assertEqual(ready(base,False),1)
            self.assertEqual(ready("7-normal-1",False),0)
            # Never overwrite a working pack if one of the new files is damaged.
            for model in pro_ai.EXTRA:
                (src/model).write_bytes(b"changed")
                with self.assertRaises(ValueError):
                    pro_ai.prepare_plus(self.install,src,pack,windows=win)
                self.assertEqual(ready(rules),2)
                (src/model).write_bytes(b"fixture")
            extra = pack/"ProAI"/"extra.onnx"
            extra.write_bytes(b"fixture")
            with self.assertRaisesRegex(ValueError, "unexpected"):
                ready(rules)
            extra.unlink()
            (pack/"ProAI"/"cptfalcon_d21_wizzrobe_v1_b50.onnx").unlink()
            self.assertEqual(ready(base),1)
            with self.assertRaisesRegex(ValueError,"Plus"):
                ready(rules,False)
            pro_ai.check(self.install,windows=win)

    def test_partner_requires_a_complete_cache_even_with_vanilla_rivals(self):
        spec="7-easy-33811-curated-vanilla-off"
        with self.assertRaisesRegex(ValueError, "Pro AI unavailable"):
            pro_ai.ready(spec, self.install, optional=True, partner=True)
        pro_ai.prepare(self.install, self.archive, self.runtime)
        self.assertTrue(pro_ai.ready(spec, self.install, partner=True))
        self.assertFalse(pro_ai.ready(spec, self.install))

    def test_extract_checked_files_only_and_reject_unverified_inputs(self):
        pro_ai.prepare(self.install, self.archive, self.runtime)
        pro_ai.check(self.install)
        models = self.install / "ProAI"
        self.assertEqual({p.name for p in models.iterdir()}, {"catalog.json", *pro_ai.BUNDLED})
        for bad in (self.runtime, self.archive):
            old = bad.read_bytes()
            bad.write_bytes(b"wrong")
            with self.assertRaises(ValueError):
                pro_ai.prepare(self.install, self.archive, self.runtime)
            pro_ai.check(self.install)
            bad.write_bytes(old)

    def test_refuse_missing_corrupt_or_extra_policies_on_both_platforms(self):
        pro_ai.prepare(self.install, self.archive, self.runtime)
        (self.install / "onnxruntime.dll").write_bytes(b"windows")
        models = self.install / "ProAI"
        for win in (False, True):
            pro_ai.check(self.install, windows=win)
            for file in (models / pro_ai.BUNDLED[0], models / "catalog.json",
                         self.install / ("onnxruntime.dll" if win else "libonnxruntime.so")):
                old = file.read_bytes()
                file.unlink()
                with self.assertRaises(OSError):
                    pro_ai.check(self.install, windows=win)
                file.write_bytes(b"x" * len(old))
                with self.assertRaises(ValueError):
                    pro_ai.check(self.install, windows=win)
                file.write_bytes(old)
            extra = models / "extra.onnx"
            extra.write_bytes(b"fixture")
            with self.assertRaisesRegex(ValueError, "unexpected"):
                pro_ai.check(self.install, windows=win)
            extra.unlink()

    def test_adaptive_invite_needs_a_complete_model_install_on_both_platforms(self):
        from native.invite import classic_settings
        spec=classic_settings("7-normal-33811-curated-adaptive-off")
        for windows in (False,True):
            with self.assertRaisesRegex(ValueError,"Pro AI unavailable"):
                pro_ai.ready(spec,self.install,windows=windows)
        pro_ai.prepare(self.install,self.archive,self.runtime)
        (self.install/"onnxruntime.dll").write_bytes(b"windows")
        for windows in (False,True):
            self.assertTrue(pro_ai.ready(spec,self.install,windows=windows))

    def test_preflight_requires_a_full_verified_pair_only_when_selected(self):
        from native.invite import classic_settings
        normal = classic_settings("7-easy-33811")
        pro = classic_settings("7-easy-33811-curated-pro-off")
        self.assertFalse(pro_ai.ready(normal, self.install, windows=False))
        self.assertFalse(pro_ai.ready(normal, self.install, windows=True))
        for win in (False, True):
            with self.assertRaisesRegex(ValueError, "Pro AI unavailable"):
                pro_ai.ready(pro, self.install, windows=win)
        pro_ai.prepare(self.install, self.archive, self.runtime)
        self.assertTrue(pro_ai.ready(pro, self.install, windows=False))
        (self.install / "onnxruntime.dll").write_bytes(b"windows")
        self.assertTrue(pro_ai.ready(pro, self.install, windows=True))

    def test_windows_benchmark_stages_msvc_dlls_and_uses_uncached_verify(self):
        pro_ai.prepare(self.install, self.archive, self.runtime)
        (self.install / "onnxruntime.dll").write_bytes(b"windows")
        for dll in ("msvcp140.dll", "msvcp140_1.dll", "vcruntime140.dll", "vcruntime140_1.dll"):
            (self.install / dll).write_bytes(b"msvc")
        packaged = self.base.parent / "host.exe"
        packaged.write_bytes(b"mz")
        staged = []
        def fake_run(cmd, *, cwd, env, check, timeout, stdout, stderr):
            staged.extend(sorted(p.name for p in Path(cwd).iterdir()))
            (Path(cwd) / "ai-bench.txt").write_text("4.2 5.9\n")
        with patch.object(pro_ai, "LOCAL", self.base), \
             patch.object(pro_ai, "require_base", wraps=pro_ai.require_base) as req, \
             patch.object(pro_ai, "boss_ready", return_value=False) as br, \
             patch("subprocess.run", side_effect=fake_run):
            result = pro_ai.benchmark_pro_ai(self.install, windows=True, bosses=self.base / "no-bosses")
        self.assertFalse(req.call_args.kwargs["cached"])
        self.assertFalse(br.call_args.kwargs["cached"])
        for dll in ("onnxruntime.dll", "msvcp140.dll", "msvcp140_1.dll", "vcruntime140.dll", "vcruntime140_1.dll"):
            self.assertIn(dll, staged)
        self.assertEqual(result["ms"], 4.2)
        self.assertFalse(result["heavyTested"])
        self.assertFalse(result["heavySafe"])
