#!/usr/bin/env python3
"""Isolated verification harness for The Last Heart GUI launcher and companion surfaces."""
import argparse
import json
import os
from pathlib import Path
import re
import select
import shutil
import signal
import stat
import subprocess
import sys
import time
import urllib.error
import urllib.request
from urllib.parse import urlsplit

REPO = Path(__file__).resolve().parents[4]
PY = REPO / ".local/remote-env/bin/python"
BASE_TMP = Path("/tmp")


def run_dir(run_id: str) -> Path:
    safe = re.sub(r"[^A-Za-z0-9._-]", "_", run_id)
    if not safe:
        raise SystemExit("Invalid --run-id")
    return BASE_TMP / f"last-heart-verify-{safe}"


def session_path(run_id: str) -> Path:
    return run_dir(run_id) / "session.json"


def private_dir(path: Path, *, create=False):
    if create:
        path.mkdir(mode=0o700, exist_ok=True)
    info = path.lstat()
    if not stat.S_ISDIR(info.st_mode) or info.st_uid != os.getuid():
        raise SystemExit(f"Unsafe verification directory: {path}")
    path.chmod(0o700)


def private_file(path: Path):
    fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    os.fchmod(fd, 0o600)
    return os.fdopen(fd, "w", encoding="utf-8")


def load_session(run_id: str) -> dict:
    path = session_path(run_id)
    if not path.parent.exists():
        raise SystemExit("Missing verification directory.")
    private_dir(path.parent)
    if not path.is_file():
        raise SystemExit(f"No session found at {path}. Run `launch` first.")
    info = path.lstat()
    if not stat.S_ISREG(info.st_mode) or info.st_uid != os.getuid() or info.st_mode & 0o077:
        raise SystemExit("Unsafe session file.")
    sess = json.loads(path.read_text(encoding="utf-8"))
    if sess["run_id"] != run_id:
        raise SystemExit("Session run ID mismatch.")
    for name in ("data", "proof"):
        folder = path.parent / name
        if str(folder) != sess[name+"_dir"]:
            raise SystemExit("Session directory mismatch.")
        private_dir(folder)
    return sess


def api_request(sess: dict, path: str, *, method: str = "GET", body: dict | None = None) -> tuple[int, dict]:
    data = json.dumps(body).encode("utf-8") if body is not None else None
    req = urllib.request.Request(
        f"{sess['url']}{path}",
        data=data,
        method=method,
        headers={
            "X-Launcher-Token": sess["token"],
            **({"Content-Type": "application/json"} if data is not None else {}),
        },
    )
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            return resp.status, json.loads(resp.read().decode("utf-8"))
    except urllib.error.HTTPError as err:
        raw = err.read().decode("utf-8", errors="replace")
        try:
            payload = json.loads(raw)
        except json.JSONDecodeError:
            payload = {"raw": raw}
        return err.code, payload


def launch_command(port, data_dir):
    python_bin = str(PY if PY.is_file() else Path(sys.executable))
    return [python_bin, "-m", "launcher", "--port", str(port), "--no-browser", "--data-dir", str(data_dir)]


def start_time(pid):
    # Field 2 (comm) can contain spaces and closing parentheses.
    fields = Path(f"/proc/{pid}/stat").read_bytes().rsplit(b")", 1)[1].split()
    return int(fields[22-3])


def pid_alive(sess: dict) -> bool:
    try:
        pid = int(sess["pid"])
        proc = Path(f"/proc/{pid}")
        cmd = launch_command(sess["port"], run_dir(sess["run_id"])/"data")
        return (proc.stat().st_uid == os.getuid() == sess["uid"]
                and start_time(pid) == sess["start_time"]
                and sess["marker"] == cmd[-2:]
                and (proc/"cmdline").read_bytes() == b"".join(os.fsencode(arg)+b"\0" for arg in cmd))
    except (OSError, ValueError, IndexError, KeyError):
        return False


def stop_launcher(sess):
    # Pin the process before validation so a recycled PID cannot receive a signal.
    try:
        fd = os.pidfd_open(int(sess["pid"]))
    except ProcessLookupError:
        return
    try:
        poll = select.poll()
        poll.register(fd, select.POLLIN)
        for action, wait_ms in ((None, 3000), (signal.SIGTERM, 500), (signal.SIGKILL, 1000)):
            if poll.poll(0):
                return
            if not pid_alive(sess):
                raise SystemExit("Launcher identity mismatch. Refusing to shut down or signal this process.")
            if action is None:
                try:
                    api_request(sess, "/api/shutdown", method="POST", body={})
                except (OSError, ValueError):
                    pass
            else:
                try:
                    signal.pidfd_send_signal(fd, action)
                except ProcessLookupError:
                    return
            if poll.poll(wait_ms):
                return
        raise SystemExit("Launcher has not exited. Session retained.")
    finally:
        os.close(fd)


def git_head() -> str:
    try:
        return subprocess.check_output(["git", "-C", str(REPO), "rev-parse", "--short", "HEAD"], text=True).strip()
    except Exception:
        return "unknown"


def cmd_launch(args) -> int:
    root = run_dir(args.run_id)
    private_dir(root, create=True)
    data_dir = root / "data"
    proof_dir = root / "proof"
    log_path = root / "launcher.log"
    if session_path(args.run_id).exists():
        raise SystemExit(f"Session already exists at {session_path(args.run_id)}. Run `cleanup` first.")
    private_dir(data_dir, create=True)
    private_dir(proof_dir, create=True)

    env = os.environ.copy()
    env["PYTHONPATH"] = str(REPO / "tools")
    env["LAST_HEART_UPDATE_URL"] = ""
    env["PYTHONUNBUFFERED"] = "1"
    cmd = launch_command(args.port, data_dir)
    with private_file(log_path) as log_file:
        proc = subprocess.Popen(cmd, cwd=str(REPO), env=env, stdout=log_file, stderr=subprocess.STDOUT)
    try:
        return wait_ready(args, proc, log_path, cmd)
    except BaseException:
        if proc.poll() is None:
            proc.kill()
        proc.wait()
        raise


def wait_ready(args, proc, log_path, cmd):
    entry_url = ""
    deadline = time.monotonic() + 15.0
    while time.monotonic() < deadline:
        if proc.poll() is not None:
            raise SystemExit(f"Launcher exited early ({proc.returncode}). See {log_path}")
        text = log_path.read_text(encoding="utf-8", errors="replace")
        m = re.search(r"running at (http://127\.0\.0\.1:\d+/\?token=[^\s]+)", text)
        if m:
            entry_url = m.group(1)
            break
        time.sleep(0.1)

    if not entry_url:
        raise SystemExit(f"Timed out waiting for launcher URL. See {log_path}")

    base_url, token = entry_url.split("/?token=", 1)
    sess = {
        "run_id": args.run_id,
        "pid": proc.pid,
        "uid": os.getuid(),
        "start_time": start_time(proc.pid),
        "port": args.port,
        "marker": cmd[-2:],
        "url": base_url,
        "entry_url": entry_url,
        "token": token,
        "data_dir": cmd[-1],
        "proof_dir": str(log_path.parent / "proof"),
        "log_path": str(log_path),
        "head": git_head(),
    }

    # Wait until /api/state answers 200 with config + env.
    ready = False
    while time.monotonic() < deadline:
        try:
            code, payload = api_request(sess, "/api/state")
            if code == 200 and "config" in payload and "env" in payload:
                ready = True
                break
        except Exception:
            pass
        time.sleep(0.1)

    if not ready:
        raise SystemExit("Launcher bound port but /api/state did not become ready.")

    with private_file(session_path(args.run_id)) as out:
        json.dump(sess, out, indent=2)
    print(json.dumps({key: value for key, value in sess.items() if key not in ("token", "entry_url")}, indent=2))
    return 0


def cmd_doctor(args) -> int:
    sess = load_session(args.run_id)
    checks = {}
    checks["pid_alive"] = pid_alive(sess)
    if not checks["pid_alive"]:
        print(json.dumps({"ok": False, "checks": checks}, indent=2))
        return 1
    code_s, state = api_request(sess, "/api/state")
    code_r, rec = api_request(sess, "/api/records")
    checks["state_http"] = code_s
    checks["records_http"] = code_r
    checks["view"] = state.get("view")
    checks["data_dir_isolated"] = Path(sess["data_dir"]).resolve() != (REPO / ".local").resolve()
    checks["head"] = git_head()
    checks["matches_launch_head"] = checks["head"] == sess.get("head")
    checks["test_hud_built"] = (REPO / "build/test-hud").is_file()
    checks["rehearse_built"] = (REPO / "build/rehearse").is_file()
    ok = (
        checks["pid_alive"]
        and code_s == 200
        and code_r == 200
        and checks["data_dir_isolated"]
        and checks["matches_launch_head"]
    )
    print(json.dumps({"ok": ok, "checks": checks}, indent=2))
    return 0 if ok else 1


def _capture_dom(page) -> dict:
    return page.evaluate(
        """() => {
        const visible = el => {
            if (!el) return false;
            const style = window.getComputedStyle(el);
            return style.display !== 'none' && style.visibility !== 'hidden' && !el.hidden && el.getClientRects().length > 0;
        };
        return {
            title: document.title,
            help: [...document.querySelectorAll('#help,#tip,#home-description')].filter(visible).map(e => e.innerText),
            headings: [...document.querySelectorAll('h1,h2,h3')].filter(visible).map(e => e.textContent.trim()),
            buttons: [...document.querySelectorAll('button')].filter(visible).map(e => ({id: e.id, text: e.textContent.trim()})),
            selections: [...document.querySelectorAll('select')].filter(visible).map(e => ({id:e.id, value:e.value, text:e.selectedOptions[0]?.text})),
            alerts: [...document.querySelectorAll('[role="alert"],[role="status"]')].filter(visible).map(e => e.textContent.trim()).filter(Boolean),
            activeId: document.activeElement ? document.activeElement.id : '',
        };
    }"""
    )


def _chromium_exe() -> str | None:
    for name in ("chromium", "google-chrome", "google-chrome-stable"):
        found = shutil.which(name)
        if found:
            return found
    return None


def _drive_flow(sess: dict, flow: str) -> dict:
    from playwright.sync_api import sync_playwright

    proof = Path(sess["proof_dir"])
    private_dir(proof)
    artifacts = []
    console_errors = []

    with sync_playwright() as pw:
        launch_kwargs = {"headless": True, "args": ["--disable-background-networking"]}
        exe = _chromium_exe()
        if exe:
            launch_kwargs["executable_path"] = exe
        browser = pw.chromium.launch(**launch_kwargs)
        context = browser.new_context(viewport={"width": 1280, "height": 800})
        # Only loopback traffic is allowed. Intercept pack installs before they reach the server.
        def offline(route):
            url = urlsplit(route.request.url)
            if url.hostname != "127.0.0.1":
                console_errors.append(f"external request: {url.hostname}")
                route.abort()
            elif url.path.startswith("/api/install-"):
                route.fulfill(json={"mock_install": url.path})
            else:
                route.continue_()

        context.route("**/*", offline)
        page = context.new_page()
        page.on("pageerror", lambda err: console_errors.append(f"pageerror: {err}"))
        page.on("console", lambda msg: console_errors.append(f"console.{msg.type}: {msg.text}") if msg.type == "error" else None)

        page.set_default_timeout(5000)
        page.goto(sess["entry_url"], wait_until="domcontentloaded")
        page.locator("#home").wait_for()
        if page.locator("#drawer").is_visible():
            page.locator("#done").click()

        def save(name, data):
            (proof/name).write_text(json.dumps(data, indent=2), encoding="utf-8")
            artifacts.append(name)

        sizes = ((1040, 760), (1280, 800))

        def capture(name, viewports=sizes):
            for width, height in viewports:
                page.set_viewport_size(dict(width=width, height=height))
                clipped = page.evaluate("""() => {
                    const dialog = document.querySelector('dialog[open]');
                    const panel = dialog || document.querySelector('main > section:not([hidden])');
                    const bottom = dialog ? innerHeight : document.querySelector('footer').getBoundingClientRect().top;
                    return [panel,...panel.querySelectorAll('*')].filter(el => {
                        if (!el.getClientRects().length || el.closest('svg,.orbit') || el.tagName==='OPTION') return false;
                        const r = el.getBoundingClientRect();
                        // History scrolls vertically inside its own viewport. Check its full
                        // content bounds while still checking the drawer against the window.
                        const body = el.closest('#career-body');
                        const history = body && !document.querySelector('#history-page').hidden &&
                                        getComputedStyle(body).overflowY === 'auto';
                        if (dialog && (((!history || el !== body) && el.scrollHeight > el.clientHeight+1) || el.scrollWidth > el.clientWidth+1)
                            && !el.matches('input,textarea') && el.clientHeight) return true;
                        if (history && el !== body) {
                            const box = body.getBoundingClientRect();
                            const top = box.top - body.scrollTop;
                            return r.top < top-1 || r.bottom > top+body.scrollHeight+1 ||
                                   r.left < box.left-1 || r.right > box.right+1;
                        }
                        return r.top < -1 || r.bottom > bottom+1 || r.left < -1 || r.right > innerWidth+1;
                    }).map(el => el.id || el.tagName);
                }""")
                assert not clipped, (name, width, clipped)
                stem = name + ("-1040" if width == 1040 else "")
                page.screenshot(path=str(proof/(stem+".png")))
                artifacts.append(stem+".png")
                save(stem+".aria.json", _capture_dom(page))

        def click(name):
            page.locator("#"+name).click()

        if flow == "launcher-lobby":
            for name in ("host", "join-room", "solo", "couch", "career", "setup"):
                assert page.locator("#"+name).is_visible()
            capture("01-home")
            save("01-home.state.json", api_request(sess, "/api/state")[1])
            click("join-room")
            capture("01-join")
            click("cancel-join")
            click("direct")
            click("join-direct")
            capture("01-direct")
            click("cancel-direct")
            click("couch")
            page.locator("#lobby").wait_for()
            capture("02-couch")
            click("leave")
            click("solo")
            page.locator("#lobby").wait_for()
            page.locator("#headline").filter(has_text="True Solo · Pure 1v1").wait_for()
            initial = api_request(sess, "/api/state")[1]
            assert initial["playKind"] == "solo"
            assert initial["config"]["partner_mode"] == "none" and initial["config"]["solo_scaling"] == "1v1"
            save("02-solo.state.json", initial)
            capture("02-solo")
            for key in ("length", "difficulty"):
                with page.expect_response("**/api/config"):
                    click(key+"-next")
            click("extras-button")
            if page.locator("#practice").is_visible():
                click("practice")
                capture("06-practice")
            click("extras-done")
            for _ in range(4):
                if page.locator("#mode").inner_text().strip() == "Roguelike":
                    break
                with page.expect_response("**/api/config"):
                    click("mode-next")
            page.wait_for_function("document.querySelector('#mode').textContent === 'Roguelike'")
            capture("02-lobby")
            click("customize")
            page.locator("#finale").select_option("encore")
            page.locator("#reset:enabled").wait_for()
            page.locator("#rivals").hover()
            page.locator("#rivals").focus()
            assert "RL Bosses" in page.locator("#help").inner_text()
            capture("03-rules-battles")
            for key, value, detail in (
                ("boss_mode", "off", "regular trained models"),
                ("boss_mode", "bosses", "Captains"),
                ("boss_mode", "all", "regular fight"),
                ("pro_speed", "chill", "26f–22f"),
                ("pro_speed", "standard", "22f–18f"),
                ("pro_speed", "fast", "20f–18f"),
            ):
                control = page.locator("#"+key)
                control.focus()
                with page.expect_response("**/api/config") as response:
                    control.select_option(value)
                assert response.value.ok and api_request(sess, "/api/state")[1]["config"][key] == value
                assert detail in page.locator("#help").inner_text()
                capture("03-"+key+"-"+value)
            assert page.locator("#friendly_fire").is_disabled()
            page.locator("#review-friendly_fire").focus()
            assert "no effect in Pure 1v1" in page.locator("#help").inner_text()
            capture("03-team-attack")
            save("03-rules.state.json", api_request(sess, "/api/state")[1])
            click("twist-tab")
            page.locator("#special").select_option("mixed")
            page.locator("#twists").wait_for()
            capture("04-rules-twists")
            click("match-tab")

            def match_controls(name, partner, scaling):
                state = api_request(sess, "/api/state")[1]
                assert state["config"]["partner_mode"] == partner and state["config"]["solo_scaling"] == scaling
                alone = partner == "none"
                save(name+".state.json", state)
                for size in sizes:
                    page.set_viewport_size(dict(width=size[0], height=size[1]))
                    assert page.locator("#partner_mode").input_value() == partner
                    assert page.locator("#solo_scaling").is_visible() == alone
                    for key in ("partner", "partner_level"):
                        assert page.locator("#"+key).is_hidden() == alone
                    if alone:
                        label = "Pure 1v1" if scaling == "1v1" else "Classic Outnumbered"
                        assert page.locator("#solo_scaling option:checked").inner_text() == label
                        assert page.locator("#partner_mode option:checked").inner_text() == "None (Solo)"
                        page.locator("#solo_scaling").focus()
                    else:
                        assert page.locator("#partner_level").is_disabled() == (partner == "pro")
                        page.locator("#partner").focus()
                    capture(name, (size,))

            match_controls("05-rules-match", "none", "1v1")
            for key, value, partner in (("solo_scaling", "outnumbered", "none"),
                                        ("partner_mode", "cpu", "cpu"),
                                        ("partner_mode", "pro", "pro"),
                                        ("partner_mode", "none", "none")):
                control = page.locator("#"+key)
                control.focus()
                with page.expect_response("**/api/config") as changed:
                    control.select_option(value)
                assert changed.value.ok
                match_controls("05-"+value, partner, "outnumbered")
                if partner == "none":
                    assert "Classic Outnumbered · 1v1 → 1v2 → 1v3" in page.locator("#help").inner_text()
                elif partner == "pro":
                    help_text = page.locator("#help").inner_text()
                    if page.locator("#partner_level option:checked").inner_text() == "Pro":
                        assert "D-Left to split, Right to focus, Up to protect or Down to play safe" in help_text
                    else:
                        assert "CPU level 7" in help_text
                    click("battle-tab")
                    page.locator("#friendly_fire").focus()
                    assert "recovering" in page.locator("#help").inner_text()
                    capture("05-pro-team-attack")
                    click("match-tab")
            with page.expect_response("**/api/config"):
                page.locator("#solo_scaling").select_option("1v1")
            click("reset")
            page.locator("#reset:disabled").wait_for()
            reset = api_request(sess, "/api/state")[1]["config"]
            assert reset["boss_mode"] == "bosses" and reset["pro_speed"] == "standard"
            click("rules-done")
            click("extras-button")
            capture("06-extras")
            click("favorites-tab")
            click("favorite-save-0")
            page.locator("#favorite-load-0").wait_for()
            capture("06-favorites")
            click("codes-tab")
            click("copy-run")
            page.wait_for_function("document.querySelector('#run-seed').textContent.startsWith('Seed')")
            page.wait_for_function("document.querySelector('#run-feedback').textContent.length > 0")
            code = page.locator("#run-code").input_value()
            if not code:
                context.grant_permissions(["clipboard-read"])
                code = page.evaluate("navigator.clipboard.readText()")
            assert code.startswith("LHRUN.4.")
            click("paste-run")
            page.locator("#run-code").fill(code)
            capture("06-codes")
            with page.expect_response("**/api/run-code") as result:
                click("apply-run")
            assert result.value.ok
            click("extras-done")
            _, state = api_request(sess, "/api/state")
            save("06-after.state.json", state)
            assert state["view"] == "lobby" and state["config"]["mode"] == "roguelike"
            prefs = json.loads((Path(sess["data_dir"])/"launcher-prefs.json").read_text())
            assert prefs["config"] == state["config"] and prefs["favorites"]
            with page.expect_response("**/api/config"):
                click("mode-next")
            page.wait_for_function("document.querySelector('#mode').textContent === 'Boss Rush'")
            boss = api_request(sess, "/api/state")[1]
            save("07-boss-rush.state.json", boss)
            expected = dict(mode="bossrush", length=7, finale="boss", lineup="captains", boss_mode="all")
            assert expected.items() <= boss["config"].items()
            capture("07-boss-rush")
            click("leave")
            page.locator("#home").wait_for()

        elif flow == "career-records":
            root = Path(sess["data_dir"]).resolve()
            assert root == run_dir(sess["run_id"])/"data"
            cli = [str(PY), str(REPO/"tools/records.py"), "--data-dir", str(root)]
            # Exercise the normal confirmed-log importer without writing to the live career.
            campaigns = ("classic", "adventure", "roguelike", "bossrush")
            for mode, name in (("local", "adventure"), ("native", "bossrush"),
                               ("guest", "roguelike"), ("solo", "classic")):
                campaign = campaigns.index(name)
                folder = root/"arena"/("play."+mode)
                folder.mkdir(parents=True, exist_ok=True)
                seed = 12 + campaign
                boss = name == "bossrush"
                finale = min(campaign, 2)
                rules = "captains-classic" if boss else "shuffle-doubles"
                ending = ("elite", "encore", "boss")[finale]
                spec = f"7-easy-{seed}-competitive-dynamic-off-{rules}-{ending}-{name}-off-ff0"
                if mode == "solo":
                    spec = f"7-easy-{seed}-competitive-dynamic-off-shuffle-classic-elite-classic-off-std-bosses-standard-1v1"
                subprocess.run([*cli, "--register", str(folder), spec, mode], check=True, capture_output=True)
                log = folder/"campaign.log"
                if log.exists():
                    continue
                # Adventure retries its opener. Roguelike pairs Vampire Fang with Blood Oath.
                fights = ([1] if name == "adventure" else []) + list(range(1, 8))
                with log.open("x") as out:
                    for game, n in enumerate(fights, 1):
                        if mode == "solo":
                            out.write(f"record: v13 {game} 1 {seed} {n} 7 1 {int(n<3)} 2 {int(n==7)} {int(n==7)} "
                                      f"0 1 7 0 0 0 0 0 0 15 {2 if n==7 else -1} -1 0 0 0 0 0 0 "
                                      f"1 {2 if n in (3, 6, 7) else 1} 135 52 0 0 0 0 0 2 -1 1\n")
                            continue
                        loss = name == "adventure" and game == 1
                        credit = "2 20" if n == 7 else "-1 -1"
                        gear = 0
                        if name == "roguelike":
                            gear = (int(n >= 2) << 12) | (int(n >= 4) << 20)
                        deaths = int(loss), int(loss or (name == "roguelike" and n == 5))
                        scores = f"1 1 135 52 {deaths[0]} 1 95 68 {deaths[1]} 2 20"
                        out.write(f"record: v12 {game} 1 {seed} {n} 7 {2-sum(deaths)} {int(n<3 and not loss)} "
                                  f"{0 if boss else 2} {int(n==7)} 0 "
                                  f"0 1 7 0 {2 if boss else 0} {0 if boss else 3} {finale} 0 0 15 "
                                  f"{credit} 0 {campaign} {int(mode=='guest')} {gear} {2 if boss else 0} 0 {scores}\n")
            click("career")
            page.locator("#medals .mark").first.wait_for()
            _, rec = api_request(sess, "/api/records")
            save("career.records.json", rec)
            assert rec["totals"]["clears"] == 4 and len(rec["roguelikeBuilds"]) == 1
            assert set(rec["byMode"]) == set(campaigns)
            tiles = page.locator("#by-mode .mark")
            assert tiles.count() == 4
            for name, stats in rec["byMode"].items():
                assert stats == dict(runs=1, wins=7, clears=1, bestProgress=7)
                title = "Boss Rush" if name == "bossrush" else name.title()
                assert "1 run · 1 clear · 7 fights won" in tiles.filter(has_text=title).inner_text()
            assert len(rec["medals"]) == page.locator("#medals .mark").count() == 9
            assert page.locator("#medals .earned").count() == 9
            assert page.locator("#finales .earned").count() == 3
            assert "Boss Slayer" in page.locator("#medals").inner_text()
            for medal in rec["medals"]:
                assert medal["earned"] and medal["name"] in page.locator("#medals").inner_text()
            capture("career")
            page.keyboard.press("PageDown")
            assert page.locator("#wall .mark").count() == 26
            assert page.locator("#wall .earned").count() == rec["clearWall"]["clearedCount"]
            capture("career-wall")
            page.keyboard.press("PageDown")
            solo, duo = rec["recentRuns"][:2]
            assert solo["runCard"]["runCode"].startswith("LHRUN.4.")
            assert solo["soloFormat"] == 1 and solo["runCard"]["team"] == "Solo (1v1)"
            assert duo["build"]["cursed"] == ["Blood Oath"]
            assert duo["build"]["synergies"] == ["Crimson Pact"]
            assert "Crimson Pact" in page.locator("#builds").inner_text()
            assert "Cursed Clear" in duo["highlights"]
            context.grant_permissions(["clipboard-read", "clipboard-write"], origin=sess["url"])

            def check_card(index, run, name, size):
                row = page.locator("#recent-runs > div").nth(index)
                assert run["teamStats"]["totals"]["fightsRecorded"] == 7
                kos = 10 if run.get("soloFormat") else 7
                stats = f"P1 Fox · {kos} KOs · 945% dealt · 364% taken · 0 deaths · 7 saved"
                assert stats in row.inner_text() and stats in run["cardText"]
                if index == 0:
                    assert "Solo (1v1)" in row.inner_text() and "Solo (1v1)" in run["cardText"]
                    assert "P2" not in row.inner_text() and "P2" not in run["cardText"]
                    assert "Run Code LHRUN.4." in run["cardText"]
                    click("overview-tab")
                    assert row.is_hidden()
                    assert page.locator("#latest-card").inner_text() == "View Run Card"
                    click("latest-card")
                else:
                    for detail in ("P2 Falco · 7 KOs · 665% dealt · 476% taken · 1 death · 6 saved",
                                   "Co-MVPs", "Cursed Clear", "Blood Oath", "Crimson Pact"):
                        assert detail in row.inner_text() and detail in run["cardText"]
                    click(f"view-card-{index}")
                preview = page.locator(f"#run-card-{index}")
                preview.wait_for()
                assert preview.inner_text() == run["cardText"]
                assert page.locator(f"#view-card-{index}").get_attribute("aria-expanded") == "true"
                copy_status = "Run Card copied · Seed " + str(run["seed"])
                page.evaluate("navigator.clipboard.writeText('')")
                click(f"copy-card-{index}")
                page.locator("#career-status").filter(has_text=copy_status).wait_for()
                copied = page.evaluate("navigator.clipboard.readText()")
                assert copied == run["cardText"]
                if run.get("soloFormat"):
                    assert "P2" not in copied and run["runCard"]["runCode"] in copied
                # Keep the source stats and the copied text together in the proof.
                row.evaluate("(el, block) => el.scrollIntoView({block})", "end" if index == 0 else "center")
                assert preview.evaluate("""el => {
                    const box = el.closest('#career-body').getBoundingClientRect();
                    const r = el.getBoundingClientRect();
                    return r.top >= box.top && r.bottom <= box.bottom;
                }""")
                capture(name, (size,))
                click(f"view-card-{index}")
                assert preview.is_hidden()

            for size in sizes:
                page.set_viewport_size(dict(width=size[0], height=size[1]))
                check_card(0, solo, "career-solo", size)
                check_card(1, duo, "career-card", size)
            click("sky-1")
            page.locator("#sky-1[aria-pressed=true]").wait_for()
            assert api_request(sess, "/api/records")[1]["sky"]["current"] == 1
            capture("career-history")
            text = subprocess.check_output(cli, text=True)
            assert "Solo (1v1)" in text and "PARTNER=none SOLO_SCALING=1v1" in text
            assert "4 clears" in text and "Crimson Pact" in text and "Boss Slayer" in text and "Rollback guest" in text
            (proof/"career.cli.txt").write_text(text)
            artifacts.append("career.cli.txt")
            click("load-seed-0")
            page.locator("#lobby").wait_for()
            loaded = api_request(sess, "/api/state")[1]["config"]
            assert loaded["seed"] == str(solo["seed"])
            assert loaded["partner_mode"] == "none" and loaded["solo_scaling"] == "1v1"
            click("leave")
            page.locator("#home").wait_for()

        elif flow == "setup-and-packs":
            click("setup")
            page.locator("#drawer[open]").wait_for()
            assert "7 policies / 19 matchups" in page.locator("#boss-card").inner_text()
            assert "3 trained fighters" in page.locator("#plus-card").inner_text()
            assert "36 policies / 43 total matchups · 827 MB" in page.locator("#boss-plus-card").inner_text()
            state = api_request(sess, "/api/state")[1]
            expansion = page.locator("#install-bosses-plus")
            if state["boss_plus_models"]:
                assert expansion.is_hidden() and "Installed" in page.locator("#boss-plus-status").inner_text()
            elif state["boss_models"]:
                with page.expect_response("**/api/install-bosses-plus") as install:
                    click("install-bosses-plus")
                assert install.value.request.method == "POST"
                assert install.value.json()["mock_install"] == "/api/install-bosses-plus"
            else:
                assert expansion.is_disabled()
            capture("setup")
            prefs_path = Path(sess["data_dir"])/"launcher-prefs.json"
            for choice in ("on", "off", "auto"):
                with page.expect_response("**/api/prefs") as pref:
                    page.locator("#heavy-ai").select_option(choice)
                assert pref.value.ok and json.loads(prefs_path.read_text())["heavy_ai"] == choice
            if state["env"]["models"]:
                page.locator("#bench-ai:enabled").wait_for(timeout=15000)
                with page.expect_response("**/api/bench-ai", timeout=15000) as test:
                    click("bench-ai")
                assert test.value.ok and test.value.request.method == "POST"
                result = test.value.json()["ai_bench"]
                assert result == json.loads(prefs_path.read_text())["ai_bench"]
                verdict = "Safe" if result["heavySafe"] else "Caution"
                status = page.locator("#bench-status")
                status.filter(has_text=verdict).wait_for()
                timings = re.search(r"([0-9.]+) ms avg · ([0-9.]+) ms p95", status.inner_text())
                assert timings and abs(float(timings[1]) - result["ms"]) <= 0.00501
                assert abs(float(timings[2]) - result["p95Ms"]) <= 0.00501
                save("setup-bench.state.json", api_request(sess, "/api/state")[1])
                capture("setup-bench")
            else:
                assert page.locator("#bench-ai").is_disabled()
                capture("setup-needs-models")
            page.keyboard.press("PageDown")
            assert page.locator("#test-pad").is_visible()
            capture("setup-online")
            page.keyboard.press("PageDown")
            with page.expect_response("**/api/check-update"):
                click("check-update")
            _, state = api_request(sess, "/api/state")
            save("setup.state.json", state)
            assert state["update"]["current"] == "4.1.0"
            assert page.locator("#app-version").inner_text() == "v4.1.0"
            assert not state["update"]["error"] and not state["prefs"]["update_url"]
            assert page.locator("#update-status").inner_text() == (
                page.locator("#app-version").inner_text()+" · Add a release URL to check for updates")
            capture("setup-updates")
            # Check a local metadata fixture only. Never install into the working tree.
            from http.server import BaseHTTPRequestHandler, HTTPServer
            from threading import Thread

            class Release(BaseHTTPRequestHandler):
                def do_GET(self):
                    body = json.dumps(dict(version="4.2.0", notes="Local verification release",
                                           assets=[dict(name="fixture.zip", url="/fixture.zip",
                                                        sha256="0"*64)])).encode()
                    self.send_response(200)
                    self.send_header("Content-Length", str(len(body)))
                    self.end_headers()
                    self.wfile.write(body)

            with HTTPServer(("127.0.0.1", 0), Release) as server:
                url = f"http://127.0.0.1:{server.server_port}/latest"
                server.timeout = 5
                worker = Thread(target=server.handle_request, daemon=True)
                worker.start()
                page.locator("#pref-update_url").fill(url)
                click("check-update")
                page.locator("#apply-update:enabled").wait_for()
                worker.join(timeout=5)
                offer = api_request(sess, "/api/state")[1]["update"]
                assert offer["available"] and offer["version"] == "4.2.0"
                assert page.locator("#update-status").inner_text() == "v4.1.0 · v4.2.0 available"
                assert "Local verification release" in page.locator("#update-notes").inner_text()
                assert json.loads((Path(sess["data_dir"])/"launcher-prefs.json").read_text())["update_url"] == url
                capture("setup-available")
                page.locator("#pref-update_url").fill("")
                with page.expect_response("**/api/check-update"):
                    click("check-update")
                assert not api_request(sess, "/api/state")[1]["update"]["available"]
            click("done")
        else:
            raise SystemExit(f"Unknown flow: {flow}")
        browser.close()

    result = {
        "ok": len(console_errors) == 0,
        "flow": flow,
        "head": git_head(),
        "proof_dir": str(proof),
        "artifacts": artifacts,
        "console_errors": console_errors,
        "viewport_clipping": [],
    }
    (proof / f"summary-{flow}.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    return result


def cmd_drive(args) -> int:
    sess = load_session(args.run_id)
    if not pid_alive(sess):
        raise SystemExit("Launcher process is not alive. Run `doctor` or re-`launch`.")
    result = _drive_flow(sess, args.flow)
    print(json.dumps(result, indent=2))
    return 0 if result["ok"] else 1


def cmd_cleanup(args) -> int:
    root = run_dir(args.run_id)
    sp = session_path(args.run_id)
    if root.exists():
        private_dir(root)
    if sp.is_file():
        stop_launcher(load_session(args.run_id))
        sp.unlink(missing_ok=True)
    data_dir = root / "data"
    if data_dir.exists():
        private_dir(data_dir)
        shutil.rmtree(data_dir)
    log_path = root / "launcher.log"
    log_path.unlink(missing_ok=True)
    proof_dir = root / "proof"
    if proof_dir.exists():
        private_dir(proof_dir)
    print(json.dumps({
        "cleaned": True,
        "proof_preserved": proof_dir.is_dir(),
        "proof_dir": str(proof_dir),
        "artifact_count": len(list(proof_dir.iterdir())) if proof_dir.is_dir() else 0,
    }, indent=2))
    return 0


def main() -> int:
    os.umask(0o077)
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest="cmd", required=True)

    p_launch = sub.add_parser("launch")
    p_launch.add_argument("--run-id", required=True)
    p_launch.add_argument("--port", type=int, default=0)
    p_launch.set_defaults(func=cmd_launch)

    p_doc = sub.add_parser("doctor")
    p_doc.add_argument("--run-id", required=True)
    p_doc.set_defaults(func=cmd_doctor)

    p_drive = sub.add_parser("drive")
    p_drive.add_argument("--run-id", required=True)
    p_drive.add_argument("--flow", required=True, choices=("launcher-lobby", "career-records", "setup-and-packs"))
    p_drive.set_defaults(func=cmd_drive)

    p_clean = sub.add_parser("cleanup")
    p_clean.add_argument("--run-id", required=True)
    p_clean.set_defaults(func=cmd_cleanup)

    args = parser.parse_args()
    return args.func(args)


if __name__ == "__main__":
    raise SystemExit(main())
