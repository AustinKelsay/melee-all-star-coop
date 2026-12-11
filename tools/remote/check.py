"""Exercise the packaged client and streamed game under Xvfb without public STUN."""
import argparse
import os
from pathlib import Path
import re
import shutil
import signal
import subprocess
import tempfile
import time
from zipfile import ZipFile

from Xlib import X, XK, display, protocol
from Xlib.ext import xtest
from playwright.sync_api import sync_playwright

from arena_window import verify_pair, verify_scores
from arena_replay import check


def exercise(game, page, practice, adapter):
    display_name, auth = game.stdout.readline().strip().split(" ", 1)
    if not re.fullmatch(r":\d+", display_name) or display_name == os.getenv("DISPLAY"):
        raise RuntimeError("Expected test display")
    os.environ["XAUTHORITY"] = auth
    server = display.Display(display_name)
    game.stdout.readline()
    code = game.stdout.readline().strip()
    assert code.startswith("LAN."), "Expected a LAN invite"
    print("Invitation length", len(code), flush=True)
    if adapter:
        assert page.evaluate("isSecureContext && !!navigator.usb")
        page.add_script_tag(path="tests/remote_adapter.js")
        page.locator("#usb").click()
        page.get_by_text("GameCube ready",exact=True).wait_for(timeout=3000)
    page.locator("#invite").fill(code)
    page.locator("#join").click()
    page.locator("#reply").wait_for(state="visible", timeout=15000)
    reply = page.locator("#reply").input_value()
    print("Reply length", len(reply), flush=True)
    game.stdin.write(reply + "\n")
    game.stdin.flush()
    assert "Paste the P2" in game.stdout.readline()
    assert "P2 connected" in game.stdout.readline()
    line = game.stdout.readline().strip()
    print(line, flush=True)
    assert line.startswith("Local co-op logs: ")
    root = Path(line.split(": ",1)[1])
    page.wait_for_function("document.querySelector('video').currentTime > 0.3",timeout=35000)
    page.locator("#sound").click()
    page.wait_for_function("document.querySelector('video').videoWidth === 960")
    page.wait_for_timeout(2500)
    window, = [w for w in server.screen().root.query_tree().children
               if w.get_attributes().map_state == X.IsViewable and w.get_wm_class()
               and w.get_wm_class()[0] == "melee_source"]
    window.set_input_focus(X.RevertToParent, X.CurrentTime)
    server.sync()

    def press(host=None, guest=None, duration=.3):
        for down in (True, False):
            if host:
                xtest.fake_input(server, X.KeyPress if down else X.KeyRelease,
                                 server.keysym_to_keycode(XK.string_to_keysym(host)))
                server.sync()
            if guest and adapter:
                page.evaluate("([b,x]) => { report[29]=b; report[31]=x; }",
                              [{"f":1,"h":4}.get(guest,0) if down else 0, 218 if down and guest=="d" else 128])
            elif guest:
                (page.keyboard.down if down else page.keyboard.up)(guest)
            page.wait_for_timeout((duration if down else .3)*1000)

    def logged(pattern):
        deadline = time.monotonic() + 170
        while time.monotonic() < deadline:
            if re.search(pattern, (root/"0/output").read_text(errors="replace")):
                print("Observed", pattern, flush=True)
                page.wait_for_timeout(500)
                return
            if game.poll() is not None:
                raise RuntimeError("Host stopped")
            page.wait_for_timeout(200)
        raise TimeoutError(pattern)

    if practice:
        press("h", "h")
    else:
        press(guest="d")
    press("f", "f")
    if practice:
        logged("Clean Sweep enabled")
        logged("play: screen 3 ballot 1")
        press(guest="d")
        press("f","f")
        logged("play: screen 3 ballot 2")
        press("d")
        press("f","f")
        logged("play: screen [45]")
        print(check(root, "duo"), flush=True)
        press("f","f")
        logged("coop: game 3 port 1")
        verify_pair(root, 3, (0,0,300,300))
    else:
        logged("online frame 120 wall")
        press("a","d",4)
        logged("play: screen [35]")
        stick = verify_pair(root, 1, (0,0,0,0))
        opposite = sum(x < -.5 and stick.get((f,1),0) > .5
                       for (f,p),x in stick.items() if p == 0)
        assert opposite, "Missing independent simultaneous movement"
        assert "P2 human char 21 team 0" in (root/"0/output").read_text(errors="replace")
        print("Independent movement frames", opposite, flush=True)
    verify_scores(root, 3 if practice else 1)
    stats = page.evaluate("""async () => Array.from((await pc.getStats()).values())
        .filter(s=>s.type==='inbound-rtp').map(s=>[s.kind,s.framesDecoded,s.totalAudioEnergy])""")
    print("Decoded streams", stats, page.locator("#stats").inner_text(), flush=True)
    assert any(kind=="video" and frames>20 for kind,frames,_ in stats)
    assert any(kind=="audio" and energy>0 for kind,_,energy in stats)
    if adapter:
        server.close()
        page.evaluate("channel.close()")
        assert game.wait(timeout=20) == 2, "Expected dropped guest to end the session"
        print("Guest disconnected and host stopped")
        return
    window.send_event(protocol.event.ClientMessage(window=window,client_type=server.intern_atom("WM_PROTOCOLS"),
                      data=(32,[server.intern_atom("WM_DELETE_WINDOW"),X.CurrentTime,0,0,0])))
    server.sync()
    server.close()
    assert game.wait(timeout=20) == 0


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--practice", action="store_true")
    parser.add_argument("--adapter",action="store_true")
    args = parser.parse_args()
    with tempfile.TemporaryDirectory() as temp, sync_playwright() as driver:
        with ZipFile("dist/last-heart-guest.zip") as kit:
            assert kit.namelist() == ["guest.html"]
            kit.extract("guest.html", temp)
        browser = driver.chromium.launch(executable_path=shutil.which("chromium"), headless=True,
                                         args=["--disable-background-networking", "--disable-dev-shm-usage"])
        page = browser.new_page()
        page.on("pageerror", lambda err: print("JS error",err,flush=True))
        page.goto((Path(temp)/"guest.html").as_uri())
        cmd = ["xvfb-run","-a","-s","-screen 0 1280x720x24 -nolisten tcp","bash","-ec",
               'echo "$DISPLAY $XAUTHORITY"; exec "$@"',"bash",
               "make","-s","remote-practice" if args.practice else "remote","LAN=1"]
        with subprocess.Popen(cmd, text=True, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                              env=dict(os.environ, COOP_VIRTUAL="1"), start_new_session=True) as game:
            try:
                exercise(game,page,args.practice,args.adapter)
            finally:
                if game.poll() is None:
                    browser.close()
                    try:
                        game.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        os.killpg(game.pid,signal.SIGTERM)
        browser.close()
        print("PASS local WebRTC campaign")
