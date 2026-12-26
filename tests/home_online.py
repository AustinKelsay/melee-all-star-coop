"""Two independent desktops. No hardware, public signaling or player profiles."""
import os
from pathlib import Path
import subprocess
import tempfile
import time
from contextlib import ExitStack

from Xlib import X, XK, display, protocol
from Xlib.ext import xtest

from home_window import visible, wait
from launcher.local_signal import LocalSignalServer

engine = os.getenv("COOP_GAME_MENU") == "1"
dest = Path(".local/flow/online" if engine else ".local/home-followup")


class Seat:
    def __init__(self, stack, folder, url, seat):
        self.seat = seat
        self.data = folder / str(seat)
        self.data.mkdir()
        env = dict(os.environ, COOP_VIRTUAL="1", LAST_HEART_RECORDS_ROOT=str(self.data),
                   LAST_HEART_SIGNAL_URL=url, SDL_AUDIODRIVER="dummy")
        self.proc = subprocess.Popen(["xvfb-run", "-a", "-s", "-screen 0 960x600x24 -nolisten tcp",
            "sh", "-c", 'echo "$DISPLAY $XAUTHORITY"; exec tools/desktop/launch --home'],
            env=env, text=True, stdout=subprocess.PIPE)
        self.number, cookie = self.proc.stdout.readline().strip().split()
        self.env = dict(env, DISPLAY=self.number, XAUTHORITY=cookie)
        old = os.environ.get("XAUTHORITY")
        os.environ["XAUTHORITY"] = cookie
        try:
            self.d = display.Display(self.number)
        finally:
            if old is None:
                del os.environ["XAUTHORITY"]
            else:
                os.environ["XAUTHORITY"] = old
        self.root = self.d.screen().root
        self.window = wait(lambda: visible(self.root))[0]
        stack.callback(self.close)
        self.window.set_input_focus(X.RevertToParent, X.CurrentTime)
        self.d.sync()
        if engine:
            # The headless seat also logs frame 120, but only the visible
            # engine reports GX draw sources. Wait for the interactive page.
            wait(lambda: self.visits("[frame 120] gx sources:"), 70)
            assert self.visits("Last Heart game page 1")
            time.sleep(1)
        time.sleep(.5)
        for key in ("Down", "Down", "Return"):
            self.tap(key)
        if engine:
            time.sleep(.7)
            self.capture("online")

    def close(self):
        if self.proc.poll() is None:
            self.window.send_event(protocol.event.ClientMessage(window=self.window,
                client_type=self.d.intern_atom("WM_PROTOCOLS"),
                data=(32, [self.d.intern_atom("WM_DELETE_WINDOW"), 0, 0, 0, 0])))
            self.d.sync()
        self.d.close()
        assert self.proc.wait(10)==0

    def visits(self, message, side=0):
        return sum(message in f.read_text(errors="replace")
                   for f in self.data.glob(f"arena/*/{side}/output"))

    def tap(self, key, hold=.16):
        code = self.d.keysym_to_keycode(XK.string_to_keysym(key))
        for event in (X.KeyPress, X.KeyRelease):
            xtest.fake_input(self.d, event, code)
            self.d.sync()
            time.sleep(hold if event == X.KeyPress else .2 if engine else .13)

    def capture(self, tag):
        subprocess.run(["import", "-window", "root", str(dest / f"{tag}-{self.seat}.png")],
                       env=self.env, check=True)

    def logged(self, message):
        return any(message in f.read_text(errors="replace")
                   for f in self.data.glob(f"arena/*/{self.seat}/output"))


def run(stack, folder):
    srv = LocalSignalServer().start()
    stack.callback(srv.stop)
    host, guest = seats = [Seat(stack, folder, srv.url, i) for i in range(2)]
    host.tap("Return")
    host.tap("Down")
    host.tap("Right")
    if engine:
        time.sleep(.6)
        host.capture("host")
        # Change the host's launch ratio and return to Create Room.
        for key in ("y", "Down", "Down", "Down", "Left", "Escape"):
            host.tap(key)
        time.sleep(.7)
    host.tap("p")
    if engine:
        time.sleep(.7)
        host.capture("creating")
    code = wait(lambda: next(iter(srv.store._rooms), None))
    time.sleep(.4)
    host.capture("invite")
    guest.tap("Down")
    guest.tap("Return")
    if engine:
        time.sleep(.7)
    guest.capture("code")
    for key in code:
        guest.tap(key.lower())
    if engine:
        time.sleep(1.4)
        guest.capture("entered")
    guest.tap("Return")
    wait(lambda: not srv.store._rooms)
    time.sleep(4)
    for s in seats:
        s.capture("lobby")
    guest.tap("Return")
    time.sleep(1.5 if engine else .5)
    host.capture("ready")
    host.tap("Return")
    time.sleep(3)
    for s in seats:
        s.capture("launch")
        wait(lambda: visible(s.window), 45)
        assert visible(s.root) == [s.window]
    for s in seats:
        wait(lambda: s.logged("Last Heart game page 4" if engine else "[frame 780]"), 120)
        if engine:
            time.sleep(1.2)
        time.sleep(.6)
        assert s.d.get_input_focus().focus == visible(s.window)[0]
        s.capture("roster")
    host.tap("w", .25)
    host.tap("f")
    time.sleep(.8)
    guest.capture("picked")
    guest.tap("g", 1.4)
    for s in seats:
        if engine:
            def resumed():
                logs = [f.read_text(errors="replace") for f in s.data.glob("arena/*/0/output")]
                return sum("Last Heart room connected" in log and "[frame 120] gx sources:" in log for log in logs) >= 2
            wait(resumed, 75)
        else:
            wait(lambda: not visible(s.window), 15)
        time.sleep(.6)
        s.capture("returned")
    assert host.proc.poll() is None and guest.proc.poll() is None
    # Prove both room workers survived the hold. Ready again and launch
    # a second private game without exchanging another room code.
    guest.tap("Return")
    if engine:
        time.sleep(1.5)
        host.capture("ready-again")
    host.tap("Return")
    for s in seats:
        if engine:
            wait(lambda: s.visits("Last Heart game page 4", s.seat) >= 2, 120)
        wait(lambda: visible(s.window), 30)
        assert visible(s.root)==[s.window]
    print("PASS second Run in the original lobby", flush=True)
    print("PASS private room, two embedded rosters, guest Back and return")


if __name__ == "__main__":
    dest.mkdir(exist_ok=True, parents=True)
    with ExitStack() as stack:
        folder = Path(stack.enter_context(tempfile.TemporaryDirectory(prefix="last-heart-online-")))
        print(folder, flush=True)
        run(stack, folder)
