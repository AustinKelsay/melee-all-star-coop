#!/usr/bin/env python3
"""Isolated verification harness for The Last Heart GUI launcher and companion surfaces."""
import argparse
import json
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import sys
import time
import urllib.error
import urllib.request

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


def load_session(run_id: str) -> dict:
    path = session_path(run_id)
    if not path.is_file():
        raise SystemExit(f"No session found at {path}. Run `launch` first.")
    return json.loads(path.read_text(encoding="utf-8"))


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


def pid_alive(pid: int) -> bool:
    try:
        os.kill(pid, 0)
    except OSError:
        return False
    cmdline = Path(f"/proc/{pid}/cmdline")
    if cmdline.is_file():
        text = cmdline.read_bytes().decode("utf-8", errors="replace")
        return "launcher" in text
    return True


def git_head() -> str:
    try:
        return subprocess.check_output(["git", "-C", str(REPO), "rev-parse", "--short", "HEAD"], text=True).strip()
    except Exception:
        return "unknown"


def cmd_launch(args) -> int:
    root = run_dir(args.run_id)
    data_dir = root / "data"
    proof_dir = root / "proof"
    log_path = root / "launcher.log"
    if session_path(args.run_id).exists():
        raise SystemExit(f"Session already exists at {session_path(args.run_id)}. Run `cleanup` first.")
    data_dir.mkdir(parents=True, exist_ok=True)
    proof_dir.mkdir(parents=True, exist_ok=True)

    env = os.environ.copy()
    env["PYTHONPATH"] = str(REPO / "tools")
    env["PYTHONUNBUFFERED"] = "1"
    python_bin = str(PY if PY.is_file() else Path(sys.executable))
    cmd = [python_bin, "-m", "launcher", "--port", str(args.port), "--no-browser", "--data-dir", str(data_dir)]

    log_file = log_path.open("wb")
    proc = subprocess.Popen(cmd, cwd=str(REPO), env=env, stdout=log_file, stderr=subprocess.STDOUT)
    log_file.close()

    entry_url = ""
    deadline = time.monotonic() + 15.0
    while time.monotonic() < deadline:
        if proc.poll() is not None:
            out = log_path.read_text(encoding="utf-8", errors="replace")
            raise SystemExit(f"Launcher exited early ({proc.returncode}):\n{out}")
        text = log_path.read_text(encoding="utf-8", errors="replace")
        m = re.search(r"running at (http://127\.0\.0\.1:\d+/\?token=[^\s]+)", text)
        if m:
            entry_url = m.group(1)
            break
        time.sleep(0.1)

    if not entry_url:
        proc.terminate()
        raise SystemExit(f"Timed out waiting for launcher URL. Log:\n{log_path.read_text(errors='replace')}")

    base_url, token = entry_url.split("/?token=", 1)
    sess = {
        "run_id": args.run_id,
        "pid": proc.pid,
        "url": base_url,
        "entry_url": entry_url,
        "token": token,
        "data_dir": str(data_dir),
        "proof_dir": str(proof_dir),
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
        proc.terminate()
        raise SystemExit("Launcher bound port but /api/state did not become ready.")

    session_path(args.run_id).write_text(json.dumps(sess, indent=2), encoding="utf-8")
    print(json.dumps(sess, indent=2))
    return 0


def cmd_doctor(args) -> int:
    sess = load_session(args.run_id)
    checks = {}
    checks["pid_alive"] = pid_alive(int(sess["pid"]))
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
            headings: [...document.querySelectorAll('h1,h2,h3')].filter(visible).map(e => e.textContent.trim()),
            buttons: [...document.querySelectorAll('button')].filter(visible).map(e => ({id: e.id, text: e.textContent.trim()})),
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
    proof.mkdir(parents=True, exist_ok=True)
    artifacts = []
    console_errors = []

    with sync_playwright() as pw:
        launch_kwargs = {"headless": True}
        exe = _chromium_exe()
        if exe:
            launch_kwargs["executable_path"] = exe
        browser = pw.chromium.launch(**launch_kwargs)
        context = browser.new_context(viewport={"width": 1280, "height": 800})
        page = context.new_page()
        page.on("pageerror", lambda err: console_errors.append(f"pageerror: {err}"))
        page.on("console", lambda msg: console_errors.append(f"console.{msg.type}: {msg.text}") if msg.type == "error" else None)

        page.goto(sess["entry_url"], wait_until="domcontentloaded")
        page.wait_for_selector("#home:not([hidden]), #lobby:not([hidden])", timeout=5000)

        if flow == "launcher-lobby":
            page.wait_for_selector("#home:not([hidden])", timeout=5000)
            page.screenshot(path=str(proof / "01-home.png"))
            home_dom = _capture_dom(page)
            (proof / "01-home.aria.json").write_text(json.dumps(home_dom, indent=2), encoding="utf-8")
            _, state_before = api_request(sess, "/api/state")
            (proof / "01-home.state.json").write_text(json.dumps(state_before, indent=2), encoding="utf-8")

            # Enter Solo Run lobby
            page.get_by_role("button", name=re.compile("Solo Run")).click()
            page.wait_for_selector("#lobby:not([hidden])", timeout=5000)
            page.screenshot(path=str(proof / "02-lobby.png"))
            lobby_dom = _capture_dom(page)
            (proof / "02-lobby.aria.json").write_text(json.dumps(lobby_dom, indent=2), encoding="utf-8")

            # Cycle mode stepper to Roguelike and open Rules
            for _ in range(4):
                if page.locator("#mode").inner_text().strip() == "Roguelike":
                    break
                page.locator("#mode-next").click()
                page.wait_for_timeout(120)
            assert page.locator("#mode").inner_text().strip() == "Roguelike", "Could not cycle mode to Roguelike"
            page.locator("#customize").click()
            page.wait_for_selector("#custom:not([hidden])", timeout=5000)
            page.screenshot(path=str(proof / "03-rules-battles.png"))
            rules_dom = _capture_dom(page)
            (proof / "03-rules.aria.json").write_text(json.dumps(rules_dom, indent=2), encoding="utf-8")

            # Switch through Twists and Setup rule tabs
            page.locator("#twist-tab").click()
            page.wait_for_timeout(100)
            page.screenshot(path=str(proof / "04-rules-twists.png"))
            page.locator("#setup-tab").click()
            page.wait_for_timeout(100)
            page.screenshot(path=str(proof / "05-rules-setup.png"))
            page.locator("#rules-done").click()
            page.wait_for_selector("#custom[hidden]", state="attached", timeout=5000)

            # Open Extras
            page.locator("#extras-button").click()
            page.wait_for_selector("#extras:not([hidden])", timeout=5000)
            page.screenshot(path=str(proof / "06-extras.png"))
            page.locator("#extras-done").click()

            _, state_after = api_request(sess, "/api/state")
            (proof / "06-after.state.json").write_text(json.dumps(state_after, indent=2), encoding="utf-8")
            assert state_after["view"] == "lobby", f"Expected lobby, got {state_after['view']}"
            assert state_after["config"]["mode"] == "roguelike", f"Expected roguelike, got {state_after['config']['mode']}"
            # Verify persisted prefs on disk
            prefs_file = Path(sess["data_dir"]) / "launcher-prefs.json"
            assert prefs_file.is_file(), "Expected launcher-prefs.json to be persisted in isolated data_dir"
            persisted = json.loads(prefs_file.read_text(encoding="utf-8"))
            assert persisted["config"]["mode"] == "roguelike", "Mode change did not persist to disk"
            # Return cleanly to Home so subsequent flows start from baseline.
            page.locator("#leave").click()
            page.wait_for_selector("#home:not([hidden])", timeout=5000)
            artifacts.extend([
                "01-home.png", "02-lobby.png", "03-rules-battles.png",
                "04-rules-twists.png", "05-rules-setup.png", "06-extras.png",
                "01-home.aria.json", "02-lobby.aria.json", "03-rules.aria.json",
                "01-home.state.json", "06-after.state.json",
            ])

        elif flow == "career-records":
            page.locator("#career").click()
            page.wait_for_selector("#career-drawer[open]", timeout=5000)
            page.wait_for_timeout(200)
            page.screenshot(path=str(proof / "career.png"))
            dom = _capture_dom(page)
            (proof / "career.aria.json").write_text(json.dumps(dom, indent=2), encoding="utf-8")
            _, rec = api_request(sess, "/api/records")
            (proof / "career.records.json").write_text(json.dumps(rec, indent=2), encoding="utf-8")
            artifacts.extend(["career.png", "career.aria.json", "career.records.json"])

        elif flow == "setup-and-packs":
            page.locator("#setup").click()
            page.wait_for_selector("#drawer[open]", timeout=5000)
            page.wait_for_timeout(200)
            page.screenshot(path=str(proof / "setup.png"))
            dom = _capture_dom(page)
            (proof / "setup.aria.json").write_text(json.dumps(dom, indent=2), encoding="utf-8")
            _, state = api_request(sess, "/api/state")
            (proof / "setup.state.json").write_text(json.dumps(state, indent=2), encoding="utf-8")
            artifacts.extend(["setup.png", "setup.aria.json", "setup.state.json"])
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
    }
    (proof / f"summary-{flow}.json").write_text(json.dumps(result, indent=2), encoding="utf-8")
    return result


def cmd_drive(args) -> int:
    sess = load_session(args.run_id)
    if not pid_alive(int(sess["pid"])):
        raise SystemExit("Launcher process is not alive. Run `doctor` or re-`launch`.")
    result = _drive_flow(sess, args.flow)
    print(json.dumps(result, indent=2))
    return 0 if result["ok"] else 1


def cmd_cleanup(args) -> int:
    root = run_dir(args.run_id)
    sp = session_path(args.run_id)
    if sp.is_file():
        sess = json.loads(sp.read_text(encoding="utf-8"))
        pid = int(sess["pid"])
        try:
            api_request(sess, "/api/shutdown", method="POST", body={})
        except Exception:
            pass
        deadline = time.monotonic() + 3.0
        while time.monotonic() < deadline and pid_alive(pid):
            time.sleep(0.1)
        if pid_alive(pid):
            try:
                os.kill(pid, signal.SIGTERM)
            except OSError:
                pass
            time.sleep(0.5)
        if pid_alive(pid):
            try:
                os.kill(pid, signal.SIGKILL)
            except OSError:
                pass
        sp.unlink(missing_ok=True)
    data_dir = root / "data"
    if data_dir.exists():
        shutil.rmtree(data_dir, ignore_errors=True)
    log_path = root / "launcher.log"
    log_path.unlink(missing_ok=True)
    proof_dir = root / "proof"
    print(json.dumps({
        "cleaned": True,
        "proof_preserved": proof_dir.is_dir(),
        "proof_dir": str(proof_dir),
        "artifact_count": len(list(proof_dir.iterdir())) if proof_dir.is_dir() else 0,
    }, indent=2))
    return 0


def main() -> int:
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
