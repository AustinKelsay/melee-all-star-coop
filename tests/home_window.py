"""Private Linux smoke test. Run with make test-home-window in a prepared tree."""
import os
import re
from pathlib import Path
import subprocess
import sys
import tempfile
import time

from Xlib import X, XK, display, error, protocol
from Xlib.ext import xtest


def wait(check, timeout=20):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if result := check():
            return result
        time.sleep(.12)
    raise TimeoutError(check)


def visible(parent):
    windows = []
    for child in parent.query_tree().children:
        try:
            if child.get_attributes().map_state == X.IsViewable:
                windows.append(child)
        except error.BadWindow:
            # SDL can remove a temporary window between the two X11 requests.
            continue
    return windows


def engines(proc):
    found = set()
    todo = [str(proc.pid)]
    while todo:
        pid = todo.pop()
        child = Path("/proc")/pid
        try:
            if (child/"comm").read_text().strip() == "melee_source":
                found.add(pid)
            for children in child.glob("task/*/children"):
                todo.extend(children.read_text().split())
        except OSError:
            continue
    return found


def run(data):
    d = display.Display()
    root = d.screen().root
    assert not visible(root), "Use a private Xvfb display"
    dest = Path(os.getenv("LAST_HEART_TEST_CAPTURES", ".local/home-check"))
    dest.mkdir(parents=True, exist_ok=True)

    def snap(name):
        subprocess.run(["import", "-window", "root", str(dest / (name + ".png"))], check=True)

    def tap(key, hold=.13):
        if os.getenv("LAST_HEART_TEST_CAPTURES"):
            with (dest/"inputs.txt").open("a") as f:
                print(key, hold, file=f)
        code = d.keysym_to_keycode(XK.string_to_keysym(key))
        for event in (X.KeyPress, X.KeyRelease):
            xtest.fake_input(d, event, code)
            d.sync()
            time.sleep(hold if event == X.KeyPress else .20)

    def enter(name):
        old = set(data.glob("arena/*/0/output"))
        tap("Return")
        child = wait(lambda: visible(window))[0]
        log = (wait(lambda: set(data.glob("arena/*/0/output")) - old)).pop()
        wait(lambda: "[frame 780]" in log.read_text(errors="replace"), 100)
        assert d.get_input_focus().focus == child and visible(root) == [window]
        snap(name)
        print("PASS", name, flush=True)
        return child, log

    def engine_menu():
        game = wait(lambda: visible(window), 35)[0]
        log = wait(lambda: list(data.glob("arena/*/0/output")))[0]
        wait(lambda: "[frame 120] gx sources:" in log.read_text(errors="replace"), 100)
        assert d.get_input_focus().focus == game
        time.sleep(.8)
        snap("game-menu")

        def roster(old):
            if "continuous: local seats" in log.read_text(errors="replace"):
                wait(lambda: "continuous: roster" in log.read_text(errors="replace"), 65)
                wait(lambda: "Last Heart game page 4" in log.read_text(errors="replace"), 65)
                time.sleep(1.3)
                assert not (set(data.glob("arena/*/0/output")) - old)
                return log
            return wait(lambda: set(data.glob("arena/*/0/output")) - old, 45).pop()

        if env.get("COOP_TEST_PAUSE"):
            initial = engines(proc)
            def expect(token, count=1, timeout=25):
                wait(lambda: log.read_text(errors="replace").count(token) >= count, timeout)

            def fight(n):
                expect("continuous: roster solo", n)
                time.sleep(1.6)
                tap("w", .24)
                tap("f")
                expect("play: game coin ", n)
                tap("p")
                wait(lambda: log.read_text(errors="replace").rsplit("continuous: roster solo", 1)[1]
                     .count("online frame 180 wall") >= 2, 65)
                time.sleep(.4)
                tap("p")
                expect("continuous: paused", 1 if n == 1 else 3, 4)

            tap("p")
            fight(1)
            time.sleep(.8)
            snap("pause-menu")
            tap("s")
            tap("f")
            time.sleep(.7)
            snap("pause-run")
            for key in "g s f s d".split():
                tap(key)
            expect("continuous: audio 40")
            time.sleep(.7)
            snap("pause-settings")
            tap("g")
            tap("p")
            expect("continuous: resumed")
            time.sleep(.65)
            tap("p")
            expect("continuous: paused", 2)
            for key in "w w f s f".split():
                tap(key)
            fight(2)
            for key in "w f s f".split():
                tap(key)
            expect("continuous: home", 2)
            events = log.read_text(errors="replace")
            seeds = re.findall(r"continuous: roster solo 13 seed (\d+)", events)
            assert len(seeds) == 2 and seeds[0] == seeds[1]
            assert not re.search(r"desyncs [1-9]", events)
            assert engines(proc) == initial and visible(window) == [game]
            return
        if env.get("COOP_TEST_CONTINUOUS"):
            initial = engines(proc)
            assert len(initial) == 1, initial

            def stable():
                assert engines(proc) == initial and visible(window) == [game]
                assert len(list(data.glob("arena/*/0/output"))) == 1

            def event(token):
                wait(lambda: token in log.read_text(errors="replace"), 65)
                time.sleep(.6)
                stable()

            start = time.monotonic()
            tap("p")
            wait(lambda: "Last Heart game page 4" in log.read_text(errors="replace"), 65)
            elapsed = time.monotonic() - start
            events = log.read_text(errors="replace")
            print(f"Start to first roster page {elapsed:.2f}s", flush=True)
            assert "continuous: roster solo" in events
            assert "Last Heart game page 0" not in events.split("Last Heart game page 4")[0]
            scenes = re.findall(r"scene: major 08 minor 00 \(frame (\d+)\)", events)
            assert scenes and max(map(int, scenes)) < 26, scenes
            assert "scene: major 01 " not in events
            for script in log.parents[1].glob("*/input.txt"):
                assert script.read_text().strip() == "0"
            for seat in ("0", "1"):
                card = log.parents[1]/seat/"User/GC/CardA"
                wait(lambda: list(card.glob("*.gci")))
            stable()
            time.sleep(1.4)
            snap("continuous-solo")
            tap("g", 1.35)
            event("continuous: home")
            window.configure(width=800, height=600)
            d.sync()
            wait(lambda: game.get_geometry().width == 800 and game.get_geometry().height == 600)
            # Set custom team rules, then check them on return at compact size.
            for key in "w f s s d g s s f".split():
                tap(key)
            event("continuous: roster couch")
            time.sleep(1)
            snap("continuous-couch")
            tap("Up", 1.6)
            tap("Down", .15)
            tap("j")
            event("play: team event 17 accepted 1")
            snap("continuous-coin")
            tap("k")
            event("play: team event 18 accepted 1")
            tap("g", 1.35)
            wait(lambda: log.read_text(errors="replace").count("continuous: home") == 2)
            time.sleep(.7)
            stable()
            snap("continuous-quick-small")
            window.configure(width=1152, height=648)
            d.sync()
            wait(lambda: game.get_geometry().width == 1152 and game.get_geometry().height == 648)
            # Back from Couch returns to Couch. Move to Career & Practice.
            for key in "s s f s s f s d p".split():
                tap(key)
            event("practice 2")
            wait(lambda: log.read_text(errors="replace").count("continuous: roster solo") == 2)
            time.sleep(1)
            tap("w", .24)
            tap("f")
            event("play: game coin ")
            tap("2")
            tap("2")
            time.sleep(1)  # Let the last portrait and outfit preview finish loading.
            snap("continuous-color")
            tap("p")
            event("slippi: online game starts")
            event("online frame 180 wall")
            snap("continuous-fight")
            tap("a", 4)
            event("play: screen 5 ballot 1")
            guest = log.parent.parent / "1/output"
            wait(lambda: "coop: defeat" in guest.read_text(errors="replace"))
            assert "coop: defeat" in log.read_text(errors="replace")
            # A real costume change must survive the Teams loader on both seats.
            sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
            from classic_opener import game_start
            for side in ("0", "1"):
                replay = log.parents[1] / side / "Encounter-001.slp"
                wait(replay.is_file)
                raw = replay.read_bytes()
                p1 = game_start(raw) + 0x65
                assert raw[p1+3] == 2 and raw[p1+9] == 0, (side, raw[p1:p1+10])
            assert not (next(data.glob("last-heart-menu-*"))/"score").exists()
            time.sleep(2)
            snap("continuous-end")
            tap("g")
            wait(lambda: log.read_text(errors="replace").count("continuous: home") == 3)
            stable()
            time.sleep(.8)
            snap("continuous-return")
            tap("w")
            tap("w")
            tap("f")
            wait(lambda: log.read_text(errors="replace").count("continuous: roster couch") == 2)
            time.sleep(1.4)
            snap("continuous-fresh")
            for up, down, pick in (("w", "s", "f"), ("Up", "Down", "j")):
                tap(up, 1.8)
                tap(down, .15)
                tap(pick)
            snap("continuous-ready")
            tap("p")
            event("game 2 fight 1/13 stage")
            wait(lambda: log.read_text(errors="replace").count("online frame 180 wall") >= 4, 75)
            stable()
            snap("continuous-team")
            time.sleep(.6)
            tap("p")
            event("continuous: paused by P1")
            snap("continuous-team-paused")
            tap("j")
            event("continuous: resumed")
            stable()
            return
        if env.get("COOP_TEST_LIBRARY"):
            def visit(keys, page):
                for key in keys.split():
                    tap(key, .18)
                wait(lambda: "Last Heart library "+page in log.read_text(errors="replace"))
                time.sleep(.8)
                snap("game-"+page.lower().replace(" ", "-"))
            visit("w f f", "RUN LIBRARY")
            visit("w f s d", "SETTINGS")
            if "continuous: local seats" in log.read_text(errors="replace"):
                import json
                assert "continuous: engine profile pid" in log.read_text(errors="replace")
                assert json.loads((data/"records/game.json").read_text())["volume"] == 40
                wait(lambda: "continuous: audio 40 sounds 1" in log.read_text(errors="replace"))
                tap("s")
                tap("d")
                wait(lambda: "continuous: audio 40 sounds 0" in log.read_text(errors="replace"))
                tap("d")
                tap("w")
                tap("w")
                window.configure(width=800, height=600)
                d.sync()
                wait(lambda: game.get_geometry().width == 800)
                tap("d")
                wait(lambda: game.get_geometry().width == 1152)
                snap("game-fullscreen")
                tap("d")
                wait(lambda: game.get_geometry().width == 800)
                window.configure(width=1152, height=648)
                d.sync()
            visit("g w f s f", "CODES")
            visit("w f", "ENTER RUN CODE")
            visit("y p", "CUSTOM RUN")
            tap("g")
            for key in "s f s f".split():
                tap(key, .18)
            wait(lambda: log.read_text(errors="replace").count("Last Heart library CUSTOM RUN") == 2)
            time.sleep(.7)
            snap("game-preset")
            old = set(data.glob("arena/*/0/output"))
            tap("f")
            log = roster(old)
            wait(lambda: "[frame 780]" in log.read_text(errors="replace"), 100)
            time.sleep(.8)
            snap("game-library-select")
            return
        assert "Last Heart game page 1" in log.read_text(errors="replace")
        tap("w")
        tap("w")
        tap("f")
        tap("f")
        wait(lambda: "Last Heart game page 14" in log.read_text(errors="replace"))
        time.sleep(1.2)
        snap("game-career")
        tap("d")
        time.sleep(1.2)
        snap("game-medals")
        tap("d")
        time.sleep(1.2)
        snap("game-history")
        if env.get("COOP_TEST_HISTORY"):
            tap("f")
            wait(lambda: "Last Heart library HISTORY" in log.read_text(errors="replace"))
            tap("f")
            time.sleep(.7)
            snap("career-detail")
            for key in "g g f f s d".split():
                tap(key)
            time.sleep(.6)
            snap("career-practice")
            tap("f")
            wait(lambda: "roster couch 7 seed 17 practice 3" in log.read_text(errors="replace"))
            return
        tap("d")
        time.sleep(1.2)
        snap("game-skies")
        if "continuous: local seats" in log.read_text(errors="replace"):
            tap("f")
            # A fresh profile has just one sky. Confirm must leave it alone.
            time.sleep(.5)
            assert not (data/"records/sky").exists()
            if env.get("COOP_TEST_PROFILE"):
                return
        tap("g")
        tap("s")
        tap("f")
        wait(lambda: "Last Heart live model " in log.read_text(errors="replace"))
        time.sleep(1.6)
        snap("game-trophy")
        tap("s")
        tap("f")
        time.sleep(1.2)
        snap("game-inspect")
        tap("d")
        wait(lambda: log.read_text(errors="replace").count("Last Heart live model ")>=2)
        time.sleep(1.6)
        snap("game-next")
        if env.get("COOP_TEST_WALL"):
            for fighter in range(2, 26):
                tap("d", .22)
                wait(lambda: f"Last Heart live model {fighter}," in log.read_text(errors="replace"))
                time.sleep(1.25)
                snap(f"game-wall-{fighter:02}")
            tap("d", .22)
            wait(lambda: log.read_text(errors="replace").count("Last Heart live model 0,") == 2)
            return
        tap("g")
        tap("s")
        tap("f")
        tap("s")
        tap("d")
        time.sleep(1.2)
        snap("game-practice")
        if env.get("COOP_TEST_COLLECTION"):
            old = set(data.glob("arena/*/0/output"))
            tap("p")
            log = roster(old)
            wait(lambda: "[frame 780]" in log.read_text(errors="replace"), 100)
            time.sleep(.7)
            snap("game-practice-select")
            tap("w", .24)
            tap("f")
            wait(lambda: "play: game coin " in log.read_text(errors="replace"))
            tap("p")
            wait(lambda: "fight 2/13 stage" in log.read_text(errors="replace"), 75)
            wait(lambda: "online frame 180 wall" in log.read_text(errors="replace"), 60)
            assert "record: " not in log.read_text(errors="replace")
            snap("game-practice-fight")
            return
        tap("g")
        tap("g")
        tap("s")
        tap("s")
        # Confirming a local mode goes directly to the roster. The Y panel
        # on the roster is the single local rules editor.
        partner = env.get("COOP_TEST_PARTNER") == "1"
        old = set(data.glob("arena/*/0/output"))
        tap("f")
        log = roster(old)
        wait(lambda: "[frame 780]" in log.read_text(errors="replace"),100)
        time.sleep(.7)
        snap("game-select")

        # Sample the first row of portraits, away from both the header and
        # the character chips. The private display spans the full window.
        def portrait_strip():
            width, height = root.get_geometry().width, root.get_geometry().height
            return root.get_image(width//4, height*18//100, width//2, height//30,
                                  X.ZPixmap, 0xffffffff).data

        portraits = portrait_strip()
        code = d.keysym_to_keycode(XK.string_to_keysym("r"))
        xtest.fake_input(d, X.KeyPress, code)
        d.sync()
        wait(lambda: "Last Heart game page 12" in log.read_text(errors="replace"))
        time.sleep(1.5)
        time.sleep(1.2)
        snap("game-map")
        xtest.fake_input(d, X.KeyRelease, code)
        d.sync()

        def covered():
            strip = portrait_strip()
            return sum(abs(a - b) > 22 for a, b in zip(portraits, strip)) > len(strip) // 3

        # A logged page can lead presentation by several frames under
        # software rendering. Wait for the map to give way to the roster first.
        wait(lambda: not covered(), 8)
        tap("y")
        wait(lambda: "Last Heart game page 2" in log.read_text(errors="replace"))
        wait(covered, 8)
        snap("game-rules")
        tap("s")
        tap("s")
        tap("d")
        time.sleep(.7)
        snap("game-difficulty")
        if partner:
            tap("s")
            tap("d")  # Partner Off to CPU on Run
            time.sleep(.7)
            snap("game-cpu")
            tap("2")  # Team & Options starts on Partner Fighter
            tap("d")
            tap("s")
            tap("d")
            time.sleep(1.5)
            snap("game-partner")
        tap("f")
        wait(lambda: not covered(), 8)
        time.sleep(1.6)
        snap("game-applied")
        assert "play: settings 13 Hard" in log.read_text(errors="replace")
        if partner:
            assert "partner 21 level 8" in log.read_text(errors="replace")
            return
        tap("w", .24)
        tap("f")
        wait(lambda: "play: game coin " in log.read_text(errors="replace"))
        tap("p")
        wait(lambda: "slippi: online game starts" in log.read_text(errors="replace"), 75)
        time.sleep(3)
        snap("game-fight")
        wait(lambda: "online frame 180 wall" in log.read_text(errors="replace"), 60)
        snap("game-hud")
        assert "Last Heart game page 3" in log.read_text(errors="replace")
        assert visible(root) == [window]

    def back():
        tap("g", 1.25)
        wait(lambda: not visible(window))
        wait(lambda: d.get_input_focus().focus == window)
        time.sleep(.7)
        assert visible(root) == [window]

    env = dict(os.environ, COOP_VIRTUAL="1", SDL_AUDIODRIVER="dummy", LAST_HEART_RECORDS_ROOT=str(data))
    if env.get("COOP_TEST_HISTORY"):
        # An isolated score fixture, outside both live play folders.
        sys.path.insert(0, "tools")
        from records import register
        fixture = data/"records/arena/play.fixture"
        (fixture/"0").mkdir(parents=True)
        register(data, fixture, "7-easy-17", "local")
        (fixture/"0/campaign.log").write_text(
            "record: v12 1 1 17 1 7 2 0 2 0 0 0 1 1 0 0 3 2 0 0 15 -1 -1 1 0 0 0 0 0 "
            "1 2 145 11 0 1 50 36 0 2 20\n")
    proc = subprocess.Popen(["tools/desktop/launch", "--home"], env=env)
    window = None
    try:
        window = wait(lambda: visible(root))[0]
        window.set_input_focus(X.RevertToParent, X.CurrentTime)
        d.sync()
        time.sleep(.5)
        if env.get("COOP_GAME_MENU") == "1":
            return engine_menu()
        snap("home")
        tap("Return")
        snap("run")
        prefs = data / "prefs.json"
        prefs.write_text('{"disc":"/missing-disc.iso"}')
        tap("Return")
        time.sleep(2)
        assert not visible(window) and proc.poll() is None and not list(data.glob("arena/*/0/output"))
        snap("failure")
        prefs.unlink()
        game, log = enter("solo-roster")
        tap("w", .24)
        tap("f")
        wait(lambda: "play: game coin " in log.read_text(errors="replace"))
        snap("picked")
        tap("g")
        wait(lambda: "play: game coin -1" in log.read_text(errors="replace"))
        window.configure(width=800, height=600)
        d.sync()
        wait(lambda: game.get_geometry().width == 800 and game.get_geometry().height == 600)
        time.sleep(.8)
        snap("small")
        back()
        snap("returned")
        tap("Escape")
        tap("Down")
        tap("Return")
        _, log = enter("couch-roster")
        back()
        tap("Escape")
        tap("Up")
        tap("Return")
        _, log = enter("reentry")
        tap("w", .24)
        tap("f")
        wait(lambda: "play: game coin " in log.read_text(errors="replace"))
        tap("p")
        wait(lambda: "slippi: online game starts" in log.read_text(errors="replace"), 75)
        time.sleep(3)
        snap("fight")
        assert visible(root) == [window]
    finally:
        if proc.poll() is None and window:
            window.send_event(protocol.event.ClientMessage(window=window,
                client_type=d.intern_atom("WM_PROTOCOLS"), data=(32, [d.intern_atom("WM_DELETE_WINDOW"), 0, 0, 0, 0])))
            d.sync()
        try:
            assert proc.wait(6) == 0
        except subprocess.TimeoutExpired:
            proc.terminate()
            proc.wait(5)
            raise
        d.close()


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="last-heart-home-") as folder:
        print(folder, flush=True)
        run(Path(folder))
        print("PASS local pause, settings, resume, same-seed restart and quit" if os.getenv("COOP_TEST_PAUSE") else
              "PASS recent Run inspection and practice" if os.getenv("COOP_TEST_HISTORY") else
              "PASS one game process and window through Practice, results and Couch" if os.getenv("COOP_TEST_CONTINUOUS") else
              "PASS settings, Run Code round trip and preset to fighter select" if os.getenv("COOP_TEST_LIBRARY") else
              "PASS all 26 live fighters and cache wrap" if os.getenv("COOP_TEST_WALL") else
              "PASS in-game menu and Practice fight 2 / 13" if os.getenv("COOP_TEST_COLLECTION") else
              "PASS in-game menu and CPU partner" if os.getenv("COOP_TEST_PARTNER") == "1" else
              "PASS in-game menu, setup and fight" if os.getenv("COOP_GAME_MENU") == "1" else
              "PASS recovery, focus, resize, Solo, Couch, re-entry, combat and close")
