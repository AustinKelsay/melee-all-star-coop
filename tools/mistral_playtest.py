"""Opt-in Solo playtest. The model sees isolated game frames and chooses bounded actions."""
import argparse
import base64
import http.client
from concurrent.futures import ThreadPoolExecutor
from contextlib import contextmanager
from datetime import datetime, timezone
import json
import os
from pathlib import Path
import re
import signal
import subprocess
import sys
from urllib.parse import urlsplit
import time

from arena_replay import frames
from classic_opener import game_start, setup
from native.invite import version
from records import FIGHTERS

ROOT = Path(__file__).resolve().parents[1]
MODEL = "tailnet-spark/mistral-5-nano"
TACTICS = ("jab", "special", "smash")
CAMPAIGN_UPDATES = (480, 1200, 2400)


def ask(frame, prompt, timeout):
    """One bounded vision request to the configured private OpenCode provider."""
    config = Path.home()/".config/opencode/opencode.json"
    provider, model = MODEL.split("/")
    options = json.loads(config.read_text())["provider"][provider]["options"]
    url = urlsplit(options["baseURL"])
    if not url.hostname or url.scheme not in ("http","https") or url.username or url.query or url.fragment:
        raise ValueError("Expected a private OpenCode provider URL")
    # Do not start an agent session. An expired CLI can leave the shared server
    # generating tokens and using tools long after the game moves on.
    sheet = frame.parent.name == "audit"
    start = time.monotonic()
    image = subprocess.check_output(["magick", str(frame), "-resize", "1280x960>" if sheet else "1152x864>",
                                     "-strip", "-quality", "90", "jpg:-"], timeout=min(6,timeout))
    content = [{"type":"image_url", "image_url":{"url":"data:image/jpeg;base64,"+base64.b64encode(image).decode()}},
               {"type":"text", "text":prompt}]
    payload = {"model":model, "messages":[{"role":"user","content":content}],
               "reasoning_effort":"none", "chat_template_kwargs":{"enable_thinking":False},
               "temperature":0, "max_tokens":512 if sheet else 192}
    headers = {"Content-Type":"application/json", "Authorization":"Bearer "+options["apiKey"]}
    # Direct connection only. No redirects, ambient proxies or fallback models.
    client = http.client.HTTPSConnection if url.scheme == "https" else http.client.HTTPConnection
    conn = client(url.hostname, url.port, timeout=max(.1,timeout-(time.monotonic()-start)))
    stats = {"frame":frame.name, "model":MODEL, "status":"error"}
    try:
        conn.request("POST", url.path.rstrip("/")+"/chat/completions", body=json.dumps(payload), headers=headers)
        response = conn.getresponse()
        stats["http"] = response.status
        if response.status != 200:
            raise RuntimeError(f"Mistral HTTP {response.status}")
        data = json.loads(response.read())
        usage = data.get("usage") or {}
        stats.update(input=usage.get("prompt_tokens"), output=usage.get("completion_tokens"),
                     reasoning=(usage.get("completion_tokens_details") or {}).get("reasoning_tokens"))
        choice = data["choices"][0]
        message = choice["message"]
        if (choice.get("finish_reason") != "stop" or message.get("tool_calls") or
                not isinstance(message.get("content"),str) or not message["content"].strip()):
            raise ValueError("Incomplete or unexpected Mistral reply")
        stats["status"] = "ok"
        return message["content"].strip()
    except TimeoutError as exc:
        stats["status"] = "timeout"
        raise subprocess.TimeoutExpired(MODEL, timeout) from exc
    except (KeyError, TypeError, AttributeError, IndexError, json.JSONDecodeError) as exc:
        raise ValueError("Malformed Mistral response") from exc
    except (http.client.HTTPException, OSError) as exc:
        raise RuntimeError(f"Mistral connection failed ({type(exc).__name__})") from exc
    finally:
        conn.close()
        stats["seconds"] = round(time.monotonic()-start, 3)
        with (frame.parent/"inference.jsonl").open("a") as log:
            print(json.dumps(stats),file=log)


def decision(raw, choices, *, read_color=False, combat=False, expected_hearts=None):
    item = json.loads(raw.strip().removeprefix("```json").removeprefix("```").removesuffix("```"))
    if not isinstance(item, dict) or not isinstance(item.get("action"), str):
        raise ValueError("Invalid action or observation")
    action = item["action"] = item["action"].strip().lower()
    if action not in (*choices, "blocked"):
        raise ValueError("Invalid action or observation")
    if expected_hearts is not None:
        if set(item) != {"action", "hearts"}:
            raise ValueError("Invalid Sanctuary observation")
        count = item["hearts"]
        if action == "blocked" and count is None:
            item["seen"] = "Heart counter unreadable"
        elif type(count) is not int or count != expected_hearts:
            raise ValueError(f"Visible Heart count {count!r} disagrees with confirmed balance {expected_hearts}")
        else:
            item["seen"] = f"Hearts before pickup: {count}"
        return item
    if combat:
        if set(item) != {"action", "p1", "cpu"}:
            raise ValueError("Invalid action or observation")
        if action != "blocked" and item["p1"] is None and item["cpu"] is None:
            raise ValueError("Invalid action or observation: neither damage meter is visible")

        def meter(key):
            value = item[key]
            if value is None:
                return "unknown"
            # Some vision replies quote the digits. Keep the raw reply in
            # the decision log and store the same integer in observations.
            if isinstance(value, str) and re.fullmatch(r"0|[1-9][0-9]{0,2}", value):
                item[key] = value = int(value)
            if type(value) is not int or not 0 <= value <= 999:
                raise ValueError("Invalid action or observation")
            return f"{value}%"

        item["seen"] = f"P1 {meter('p1')}, CPU {meter('cpu')}"
        return item

    fields = {"action", "seen"}
    if read_color and (action != "blocked" or "color" in item):
        fields.add("color")
        color = item.get("color")
        if type(color) is not int or not 2 <= color <= 6:
            raise ValueError("Expected a non-default P1 color number")
    if set(item) != fields or not isinstance(item["seen"], str) or not 1 <= len(item["seen"].strip()) <= 240:
        raise ValueError("Invalid action or observation")
    return item


def result_screen(log):
    if "play: screen 5 ballot" in log and "coop: defeat" in log:
        return "loss"
    if re.search(r"play: screen [34] ballot|sanctuary: visit 1 before fight 2 ", log):
        return "win"
    return None


def replay_pair(room, fighter, color, scene):
    """Read the applied controller and final states, independently of the agent."""
    previous = None
    for seat in ("0", "1"):
        data = (room/seat/f"Encounter-{scene:03}.slp").read_bytes()
        p1 = game_start(data) + 0x65
        observed = data[p1], data[p1+3]+1, data[p1+9]
        if observed != (fighter, color, 0):
            raise ValueError(f"Seat {seat} recorded fighter/color/team {observed}, expected {(fighter, color, 0)}")
        applied = {}
        states = frames(data, applied=applied)
        recorded = setup(data), states, applied
        if not states or (previous is not None and previous != recorded):
            raise ValueError(f"Missing or inconsistent replay states or inputs in scene {scene}")
        previous = recorded
    return recorded


def opening_ko(states, applied, last):
    """A complete opening stock loss before the first campaign update."""
    if not 0 < last < CAMPAIGN_UPDATES[0]:
        return False
    for frame in range(last+1):
        if (frame,0) not in applied or (frame,0) not in states or (frame,2) not in states:
            return False
    return (all(states[0,p].stocks > 0 for p in (0,2)) and
            sum(states[last,p].stocks == 0 for p in (0,2)) == 1)


def verify_replays(room, fighter, color, tactics, scene=1, *, allow_early_ko=False):
    plan, states, applied = replay_pair(room, fighter, color, scene)
    inputs = [v for (frame, port), v in applied.items() if port == 0]
    counts = {"jab": sum(bool(v[5] & 256) for v in inputs),
              "special": sum(abs(v[0]) <= .6 and v[1] <= .6 and bool(v[5] & 512) for v in inputs),
              "smash": sum(abs(v[2]) > .6 for v in inputs)}
    first = min(f for f, p in states if p==0)
    last = max(f for f, p in states if p==0)
    attack_verified = any(counts[t] for t in tactics)
    if not attack_verified and not (allow_early_ko and not any(counts.values()) and
                                    opening_ko(states, applied, last)):
        raise ValueError("No selected combat input recorded for P1")
    movement = {"left": sum(v[0] < -.6 for v in inputs), "right": sum(v[0] > .6 for v in inputs),
                "jump": sum(bool(v[5] & 0xc00) for v in inputs),
                "side_special": sum(abs(v[0]) > .6 and abs(v[1]) <= .6 and bool(v[5] & 512) for v in inputs),
                "up_special": sum(v[1] > .6 and bool(v[5] & 512) for v in inputs)}
    guard = next((f for f in range(last+1) if (f,0) in applied and
                  (applied[f,0][4] > .6 or applied[f,0][5] & 0x60)), None)
    return {"first_guard_frame": guard, "fighter": FIGHTERS[fighter], "color": color, "matching_replays": 2,
            "stage": plan[0], "opponent": FIGHTERS[plan[1]], "level": plan[3],
            "start_damage": states[first,0].damage, "end_stocks": states[last,0].stocks,
            "end_damage": int(states[last,0].damage) if states[last,0].stocks else 0,
            "cpu_start_damage": states[first,2].damage if (first,2) in states else None,
            "p1_movement_frames": movement, "attack_verified": attack_verified,
            "p1_input_frames": counts, "last_frame": max(f for f, _ in states)}


class Game:
    def __init__(self, out, end):
        from Xlib import display
        self.out, self.end = out, end
        self.d = display.Display()
        self.root = self.d.screen().root
        self.window = self.child = None
        self.started = time.monotonic()

    def check(self):
        if self.proc.poll() is not None:
            raise RuntimeError("The desktop launcher exited")
        if time.monotonic() >= self.end:
            raise TimeoutError("Session time limit")
        if self.child and self.d.get_input_focus().focus != self.child:
            raise RuntimeError("Game lost focus")

    def wait(self, condition, label, seconds=30):
        limit = time.monotonic() + seconds
        while time.monotonic() < limit:
            self.check()
            if value := condition():
                return value
            time.sleep(.12)
        raise TimeoutError(label)

    def log(self):
        return self.path.read_text(errors="replace")

    def open(self):
        from Xlib import X
        from home_window import visible
        def embedded():
            for w in visible(self.root):
                if w.get_wm_class() == ("last-heart-home", "last-heart-home") and visible(w):
                    return w, visible(w)[0]
        self.window, child = self.wait(embedded, "Embedded game", 55)
        child.set_input_focus(X.RevertToParent, X.CurrentTime)
        self.d.sync()
        self.child = child
        self.path = self.wait(lambda: next(self.out.glob("arena/*/0/output"), None), "Private game log")
        self.wait(lambda: "[frame 120] gx sources" in self.log() and "Last Heart game page 1" in self.log(),
                  "Native Home", 75)
        time.sleep(1.4)

    def tap(self, key, duration=.15, *, combat=False, until=None):
        from Xlib import X, XK
        from Xlib.ext import xtest
        self.check()
        started = time.monotonic()
        # Menu keys include named keysyms like Return. Combat uses a chord
        # of single characters, e.g. inward drift + up + special.
        keys = key if combat else (key,)
        pressed = []
        try:
            for name in keys:
                code = self.d.keysym_to_keycode(XK.string_to_keysym(name))
                xtest.fake_input(self.d, X.KeyPress, code)
                pressed.append(code)
            self.d.sync()
            if until is None:
                time.sleep(duration)
            else:
                while (duration is None or time.monotonic()-started < duration) and not until():
                    self.check()
                    time.sleep(.016)
        finally:
            for code in reversed(pressed):
                xtest.fake_input(self.d, X.KeyRelease, code)
            self.d.sync()
            held = round(time.monotonic()-started, 3) if until else duration
            with (self.out/"inputs.jsonl").open("a") as log:
                print(json.dumps({"time": round(started-self.started, 3), "key": key, "hold": held}), file=log)
        if until is None:
            time.sleep(.045 if combat else .14)

    def snap(self, label, *, during=None):
        self.check()
        frame = self.out/(label+".png")
        command = ["import", "-window", str(self.child.id), str(frame)]
        if during is None:
            subprocess.run(command, check=True, timeout=6)
        else:
            # Only the image command runs off-thread. Keep Xlib and input on
            # the controller thread, including during checkpoint captures.
            with ThreadPoolExecutor(max_workers=1) as pool:
                capture = pool.submit(subprocess.run, command, check=True, timeout=6)
                while not capture.done():
                    if not during():
                        break
                capture.result()
        return frame

    def close(self):
        from Xlib import protocol
        if self.proc.poll() is None and self.window:
            self.window.send_event(protocol.event.ClientMessage(window=self.window,
                client_type=self.d.intern_atom("WM_PROTOCOLS"),
                data=(32, [self.d.intern_atom("WM_DELETE_WINDOW"), 0, 0, 0, 0])))
            self.d.sync()
        self.proc.wait(10 if self.window else 1)


@contextmanager
def private_game(out, end, record, *, opener=False):
    from home_window import visible
    game = Game(out, end)
    if visible(game.root) or "xvfb-run." not in os.getenv("XAUTHORITY", ""):
        raise RuntimeError("Use make test-mistral on a fresh private display")
    env = {k: v for k, v in os.environ.items() if not k.startswith(("COOP_", "LAST_HEART_"))}
    env.update(COOP_GAME_MENU="1", COOP_VIRTUAL="1", SDL_AUDIODRIVER="dummy", SDL_VIDEODRIVER="x11",
               LIBGL_ALWAYS_SOFTWARE="1", COOP_RENDER_SCALE="1", LAST_HEART_TEST_OFFLINE="1",
               LAST_HEART_RECORDS_ROOT=str(out))
    if opener:
        env["COOP_TEST_OPENER"] = "1"
    video = None
    with (out/"launcher.log").open("w") as log:
        game.proc = subprocess.Popen(["tools/desktop/launch", "--home"], env=env,
                                     stdout=log, stderr=log, start_new_session=True)
        try:
            game.open()
            if record:
                video = subprocess.Popen(["ffmpeg", "-nostdin", "-loglevel", "error", "-f", "x11grab",
                    "-framerate", "15", "-window_id", str(game.child.id), "-i", os.environ["DISPLAY"],
                    "-c:v", "libx264", "-preset", "veryfast", "-pix_fmt", "yuv420p", str(out/"gameplay.mp4")],
                    stderr=log)
            yield game
        finally:
            try:
                if video:
                    video.send_signal(signal.SIGINT)
                    video.wait(8)
                    if video.returncode not in (0, 255) or not (out/"gameplay.mp4").stat().st_size:
                        raise RuntimeError("Recording failed")
            finally:
                if video and video.poll() is None:
                    video.kill()
                    video.wait()
                try:
                    game.close()
                finally:
                    if game.proc.poll() is None:
                        os.killpg(game.proc.pid, signal.SIGKILL)
                        game.proc.wait()
                    game.d.close()


def opener_sample(log, *, previous=False):
    # Read only complete lines. A replay sample may still be in flight.
    marker = "opener: "
    end = log.rfind("\n")
    if end < 0:
        return None
    start = log.rfind(marker, 0, end)
    if previous and start >= 0:
        start = log.rfind(marker, 0, start)
    if start < 0:
        return None
    return tuple(map(float, log[start+len(marker):log.index("\n",start)].split()))


def menu_settled(log, marker):
    # Page selection precedes presentation. Two renderer checkpoints
    # guarantee at least 60 more frames even on a slow virtual display.
    _, found, recent = log.rpartition(marker)
    return bool(found) and recent.count("] gx sources:") >= 2


def battle_ready(log):
    # The big GO graphic can hide both fighters on the first playable frame.
    sample = opener_sample(log)
    return bool(sample and sample[0] >= 48)


def fire_aim(sample):
    """Fox and Falco sample the stick at the end of their up-special charge."""
    if not sample or sample[-1] not in (353, 354):
        return None
    _, edge, x, y, *_ = sample
    inward = "a" if x > 0 else "d"
    if sample[-1] == 353:  # The charge landed. Launch across the floor.
        return inward
    # Pick a keyboard direction toward the lip, aiming slightly above it.
    # Below the stage, clear the underside before drifting back in.
    outside = abs(x) - (edge or 48)
    rise = 6 - y
    if outside < -7 and y < -12:
        return ("d" if x > 0 else "a") + "w"
    if rise > 2 * max(0, outside):
        return "w"
    # Keep shallow horizontal returns. Deeper down, aim diagonally while
    # in reach. Waiting for the charge to sink can miss the input lock.
    if y < -6 and outside <= 48:
        return inward + "w"
    return inward + ("w" if rise > outside * .42 else "")


def fire_ready(log, sample, margin):
    """Keep the double jump's lift and budget one input interval for a fast fall."""
    frame, y, motion = sample[0], sample[3], sample[-1]
    previous = opener_sample(log, previous=True)
    falling = 0
    if previous and previous[0] == frame - 3:
        # On takeoff the three-frame sample can include the end of a fall.
        if motion in (27, 28) and (previous[-1] not in (27, 28) or y > previous[3]):
            return False
        falling = max(0, (previous[3] - y) / 3)
    # Budget eight frames for another tap and four for sampling and input
    # delay. A fast descent can pass the ledge entirely in that interval.
    projected_y = y - 12 * falling
    if margin < -25:
        return projected_y < 18
    return y < -8 or (falling > 1 and projected_y < 6)


class Player:
    def __init__(self, game, args, report):
        self.game, self.args, self.report = game, args, report
        self.history = []
        self.turn = 0
        self.last_frame = None
        self.checkpoint = 1800
        self.last_jump = -60
        self.scene = 1
        self.offset = 0
        self.prefix = ""
        self.fighter = None
        self.tactics_at = 6
        self.attack_sent = False

    def current_log(self):
        return self.game.log()[self.offset:]

    def choose(self, label, goal, choices, *, read_color=False, pool=None, snapshot=None, expected_hearts=None):
        for attempt in range(2):
            try:
                return self.request(label, goal, choices, read_color, pool, snapshot, expected_hearts)
            except (ValueError, subprocess.TimeoutExpired):
                if attempt or pool:
                    raise
                goal += " Previous response invalid. Use exactly the specified fields and values."

    def request(self, label, goal, choices, read_color, pool, snapshot, expected_hearts):
        g = self.game
        if self.turn >= self.args.max_decisions:
            raise RuntimeError("Decision limit reached")
        frame = snapshot or g.snap(f"{self.turn:02}-{label}", during=self.steer if pool else None)
        combat = label in ("battle", "fight")
        recent = self.history[self.tactics_at:] if combat else self.history
        if combat:
            task = ("You choose combat tactics for P1 from a gameplay screenshot. No key labels are needed. "
                    "The controller handles movement, jumping and recovery. Choose jab for quick close hits, "
                    "smash for a heavy strike or special for a fighter-specific move. "
                    "A stage with damage meters is gameplay even at 0%, during GO or with airborne fighters. "
                    "Choose an attack to use when in range. Read ONLY the large bottom damage meters, P1 left, CPU right. "
                    "Ignore the top objective and timer. An off-screen icon means the fighters are apart. "
                    "Jumping and being out of reach are normal. The controller checks the distance. ")
            condition = ("only if the screenshot shows a menu or a blank screen. "
                         "If you can read both damage meters on the stage, pick an attack.")
            fields = ("action (string), p1 (bottom left damage), cpu (bottom right damage). "
                      "Use integer percentages without % signs, or null for unreadable meters. ")
        elif expected_hearts is not None:
            task = ("Use the Sanctuary screenshot only. Read the number next to the red Heart icon "
                    "in the top left BEFORE taking any action. Ignore the center bonus banner, "
                    "the pickup, the fight number and damage percentages when counting Hearts. ")
            condition = "if the screen is wrong or the counter is unreadable."
            fields = "action (string), hearts (integer from the top left counter, or null if unreadable). "
        else:
            task = "You are testing a game with a keyboard. Use the screenshot only. Visible shortcut labels count as controls. "
            condition = "if the screen is wrong. Describe any confusion in seen."
            fields = ("action (string), seen (one brief sentence about visible evidence or confusing UI, "
                      "under 140 characters). ")
        prompt = (task + goal + " Choose one action from "+", ".join(choices)+", or blocked "+condition+" "
                  "Return only a JSON object with these exact keys and no others: "+fields+
                  ("Also include color (integer, read X from the fraction X / Y immediately after the word Color. "
                   "Ignore the boxed keyboard shortcuts and the player label). " if read_color else "")+
                  ("Recent actions: "+", ".join(recent[-2:])+"." if recent or not combat else ""))
        if self.args.focus and label in ("picked","changed","rules","return"):
            prompt += " Optional observation: "+self.args.focus
        entry = {"frame": frame.name, "prompt": prompt}
        start = time.monotonic()
        self.turn += 1
        try:
            if self.args.scripted:
                item = {"action": choices[0], "seen": "Scripted input"}
                if read_color:
                    item["color"] = 2
                if expected_hearts is not None:
                    item["hearts"] = expected_hearts
            else:
                self.report["requests"] += 1
                timeout = min(45 if pool is None else 25, max(.1, g.end-start))
                if pool is None:
                    raw = ask(frame, prompt, timeout)
                else:
                    pending = pool.submit(ask, frame, prompt, timeout)
                    while not pending.done() and not self.finished():
                        self.burst(self.history[-1])
                    raw = pending.result()
                entry["reply"] = raw[:800]
                if pool and (self.finished() or time.monotonic()-start > 12):
                    entry["discarded"] = True
                    return None
                item = decision(raw, choices, read_color=read_color, combat=combat, expected_hearts=expected_hearts)
            entry.update(item)
            self.report["observations"].append({"frame": frame.name, **item})
            g.check()
            if item["action"] == "blocked":
                raise RuntimeError("Model blocked on "+label)
            self.history.append(item["action"])
            return item
        finally:
            entry["seconds"] = round(time.monotonic()-start, 2)
            with (g.out/"decisions.jsonl").open("a") as f:
                print(json.dumps(entry), file=f)
            print(frame.name, entry.get("action", "discarded" if entry.get("discarded") else "failed"), entry.get("seen", ""), flush=True)

    def steer(self):
        # Each burst holds its input for one control interval.
        if f"coop: game {self.scene} port 0 stocks " in self.current_log():
            return False
        self.burst(self.history[-1])
        return True

    def combat_frame(self, log):
        # This is polled only after resuming combat. Waiting on a menu or
        # thinking over the paused opening frame should never count as a freeze.
        frame = max(map(int, re.findall(r"online frame (\d+) wall", log)), default=0)
        now = time.monotonic()
        if self.last_frame is None or frame > self.last_frame:
            self.last_frame, self.progress_at = frame, now
        elif now - self.progress_at > 25:
            raise TimeoutError(f"Combat stalled at frame {frame} for 25 seconds")
        return frame

    def finished(self):
        log = self.current_log()
        if f"coop: game {self.scene} port 0 stocks " in log:
            return True
        frame = self.combat_frame(log)
        if frame >= self.checkpoint:
            self.game.snap(f"{self.prefix}combat-{frame:06}", during=self.steer)
            self.checkpoint = frame+1800
            return f"coop: game {self.scene} port 0 stocks " in self.current_log()
        return False

    def burst(self, tactic):
        # The visual player chooses an attack. Between replies, steer from
        # the latest paired replay sample, including on asymmetric spawns.
        g = self.game
        log = self.current_log()
        sample = opener_sample(log)
        if not sample:
            raise RuntimeError("Missing local opener positions")
        frame, edge, x, y, rival, height, air, jumps, motion = sample
        inward = "a" if x > 0 else "d"
        toward = "a" if rival < x else "d"
        margin = (edge or 48) - abs(x)
        distance = abs(rival-x)
        fire_recovery = self.fighter in (2, 20)
        jump = height-y > 16 and distance < 28 and not air and frame-self.last_jump >= 24
        previous = opener_sample(log, previous=True)
        outward_speed = 0
        if previous and previous[0] == frame-3:
            outward_speed = (abs(x) - abs(previous[2])) / 3
        # Allow one tap plus sample/input lag to brake. Jumps and aerials
        # carry momentum beyond that interval, even after reversing.
        braking_distance = 4 + max(0, outward_speed) * (18 if air or jump else 12)
        if fire_recovery and (aim := fire_aim(sample)):
            # Only release when the game changes the aim or ends the charge.
            # A wall-clock tap can go neutral just as the launch angle locks.
            def release():
                current = self.current_log()
                if f"coop: game {self.scene} port 0 stocks " in current:
                    return True
                self.combat_frame(current)  # Keep the stall guard without starting a capture.
                return fire_aim(opener_sample(current)) != aim

            g.tap(aim, None, combat=True, until=release)
            return frame
        if motion in (252, 253):  # CliffCatch, CliffWait
            key = "h"
        elif self.fighter == 20 and motion in (350, 351, 352):
            key = inward  # A second B can shorten Falco's Phantasm.
        elif fire_recovery and motion in (355, 356, 357, 358, 359):
            key = inward
        elif air and (margin < 0 or (margin < 9 and y < -3) or
                      (fire_recovery and edge and y < -18)):
            under = fire_recovery and edge and margin > 7 and y < -12
            outward = "d" if x > 0 else "a"
            key = outward if under else inward
            near_lip = fire_recovery and margin > -10 and y < -3
            # Keep the jump outside the lip even when hitstun or a freeze
            # delays takeoff. Countersteer only while drifting underneath.
            if jumps and (fire_recovery or frame-self.last_jump >= 16):
                if near_lip:
                    key = outward if under or outward_speed < 0 else ""
                key += "h"
                self.last_jump = frame
            elif (near_lip and motion in (27, 28) and y < -15
                  and outward_speed < 0 and y > previous[3]):
                key = outward
            elif (self.fighter == 20 and not jumps and motion in (27, 28)
                  and margin < -65 and y >= 18):
                # Falco's horizontal Fire Bird ran out of travel at about 60
                # units. Use the longer side special while the jump has height.
                key = inward+"g"
            elif not jumps and (fire_ready(log, sample, margin) if fire_recovery else y < -8):
                # Stop adding inward drift near the lip. Aim during charge.
                if fire_recovery and -25 <= margin <= 0:
                    key = ""
                key += "wg"
        elif margin < braking_distance or (margin < 12 and toward != inward):
            key = inward
        elif jump:
            key = "h"
            self.last_jump = frame
        elif abs(height-y) > 16 and distance <= 18:
            key = ""  # Wait for a landing instead of swinging through a platform.
        elif distance > (10 if tactic == "jab" else 18):
            key = toward
        elif tactic == "smash":
            key = "1" if toward == "a" else "2"
        else:
            key = "f" if tactic == "jab" else "g"
        if key in ("f", "g", "1", "2"):
            self.attack_sent = True
        g.tap(key, .08, combat=True)
        return frame

    def opening(self, tactic):
        # The renderer can still show Pause after simulation resumes. Play
        # the opening tactic for half a game second before the next snapshot.
        start = None
        while not self.finished():
            frame = self.burst(tactic)
            if start is None:
                start = frame
            if frame-start >= 30:
                break

    def start(self, length=13):
        g = self.game
        self.choose("home", "Enter Solo if highlighted.", ("solo",))
        g.tap("f")
        g.wait(lambda: "continuous: roster solo" in g.log() and "Last Heart game page 4" in g.log(),
               "Solo did not open fighter select directly")
        time.sleep(1.5)
        self.choose("roster", "If fighter select is visible, choose pick. The controller moves the hand "
                    "onto a fighter and presses F to pick.", ("pick",))
        variant = getattr(self.args, "variant", 0)
        difficulty = ("Normal", "Hard", "Easy")[variant]
        if variant or length != 13:
            g.tap("y")
            g.wait(lambda: "Last Heart game page 2" in g.log(), "No difficulty menu")
            g.tap("s")
            if length != 13:
                g.tap("a" if length == 7 else "d")
            if variant:
                g.tap("s")
                g.tap("d" if variant == 1 else "a")
            g.tap("f")
            g.wait(lambda: f"play: settings {length} {difficulty}" in g.log(), "Rules did not apply")
            time.sleep(1)
        self.report["difficulty"] = difficulty
        self.report["seed"] = int(re.search(r"continuous: roster solo \d+ seed (\d+)", g.log())[1])
        g.tap("w", (.24, 1.4, .24)[variant])
        if variant == 1:
            g.tap("s", .15)
        elif variant == 2:
            g.tap("d", .25)
        g.tap("f")
        pick = g.wait(lambda: re.search(r"play: game coin (\d+)", g.log()), "No fighter selected", 8)
        self.fighter = fighter = int(pick[1])
        g.wait(lambda: menu_settled(g.log(), "play: game coin "), "Selected fighter preview", 25)
        color = self.choose("picked", "Change the selected fighter's outfit by one step.", ("next", "previous"))
        g.tap("2" if color["action"] == "next" else "1")
        time.sleep(1.3)
        self.choose("changed", "Check P1 has a non-default color and open Rules.", ("rules", "open_rules"))
        prior = g.log()
        g.tap("y")
        g.wait(lambda: menu_settled(g.log()[len(prior):], "Last Heart game page 2"), "No Fight Rules", 25)
        close = self.choose("rules", "On Fight Rules, use Cancel in the bottom row to return without changes. "
                            "Use Apply only if Cancel is unavailable.", ("cancel", "apply"))
        g.tap("g" if close["action"] == "cancel" else "f")
        g.wait(lambda: menu_settled(g.log().rpartition("Last Heart game page 2")[2],
                                    "Last Heart game page 4"), "Rules did not return to roster", 25)
        ready = self.choose("return", "On CHOOSE FIGHTERS, read P1 Color and press Fight if P1 has "
                            "an alternate outfit.", ("fight", "start"), read_color=True)
        if (color["action"] == "next") != (ready["color"] == 2):
            raise ValueError("Visible outfit disagrees with the chosen direction")
        g.tap("p")
        g.wait(lambda: "Last Heart game page 5" in g.log(), "Missing matchup")
        time.sleep(.9)
        g.snap("intro")
        return fighter, ready["color"]

    def fight(self, scene=1, offset=0, *, campaign=False):
        g = self.game
        self.scene, self.offset = scene, offset
        self.prefix = f"scene-{scene:03}-" if campaign else ""
        self.last_frame, self.last_jump, self.checkpoint = None, -60, 1800
        self.tactics_at = len(self.history)
        self.attack_sent = False
        variant = getattr(self.args, "variant", 0)
        def ended():
            return campaign and f"coop: game {scene} port 0 stocks " in self.current_log()

        # Hold shield through GO. Capture before pausing so the menu never
        # obscures the meters. Release the key even on an opening knockout.
        g.wait(lambda: ended() or "private fight countdown" in self.current_log()
               or opener_sample(self.current_log()), "Fight did not start", 75)
        def ready():
            return ended() or battle_ready(self.current_log())
        battle = None
        def capture_ready():
            nonlocal battle
            if not ready():
                return False
            if not ended():
                battle = g.snap(self.prefix+"battle")
            return True

        if not ready():
            g.tap("r", 12, combat=True, until=capture_ready)
        if ended():
            return []
        if battle is None:
            g.wait(ready, "Fight did not produce local positions", 15)
            if ended():
                return []
            battle = g.snap(self.prefix+"battle")
        if ended():
            return []
        g.tap("p")
        g.wait(lambda: ended() or "continuous: paused" in self.current_log(), "Opening pause", 6)
        if ended():
            return []
        tactics = TACTICS[variant:] + TACTICS[:variant]
        tactic = self.choose("battle", "Choose P1's first attack against the CPU.",
                             tactics, snapshot=battle)["action"]
        g.tap("p")
        g.wait(lambda: "continuous: resumed" in self.current_log(), "Resume", 6)
        self.opening(tactic)
        # Spread campaign screenshots across the fight, even with fast inference.
        # A stale reply still spends its slot. Reserve calls for later fights and Rest.
        updates = iter(CAMPAIGN_UPDATES)
        next_update = next(updates) if campaign else 0
        with ThreadPoolExecutor(max_workers=1) as pool:
            while not self.finished():
                if (next_update is not None and self.last_frame >= next_update and
                        not self.args.scripted and self.turn < self.args.max_decisions):
                    if campaign:
                        next_update = next(updates, None)
                    self.choose("fight", "P1 fights the CPU. Choose the next attack pattern.", TACTICS, pool=pool)
                    tactic = self.history[-1]
                else:
                    self.burst(tactic)
        return self.history[self.tactics_at:]

    def run(self):
        g = self.game
        fighter, color = self.start()
        tactics = self.fight()
        room = g.path.parents[1]
        g.wait(lambda: all((room/s/"Encounter-001.slp").is_file() for s in ("0", "1")),
               "Missing finalized replays")
        outcome = g.wait(lambda: result_screen(g.log()), "Missing post-fight screen")
        time.sleep(1.5)
        g.snap("result")
        if "desyncs 0 result completed" not in g.log():
            raise ValueError("Fight did not finish cleanly")
        self.report.update(verify_replays(room, fighter, color, tactics))
        self.report["outcome"] = outcome


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--record", action="store_true", help="save silent game-window video")
    parser.add_argument("--scripted", action="store_true", help="exercise the harness without a model")
    parser.add_argument("--focus", default="")
    parser.add_argument("--max-decisions", type=int, default=10, help="six menu decisions, one opening attack and optional updates")
    parser.add_argument("--max-seconds", type=int, default=210)
    args = parser.parse_args()
    if not 7 <= args.max_decisions <= 60 or not 1 <= args.max_seconds <= 900:
        parser.error("Use 7 to 60 decisions and 1 to 900 seconds")
    os.chdir(ROOT)
    sys.path.insert(0, str(ROOT/"tests"))
    stamp = version()
    if any((ROOT/".local/host"/(name+".version")).read_text().strip() != stamp for name in ("home", "native")):
        parser.error("Rebuild the private engine and Home first")
    out = ROOT/".local/mistral"/datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    out.mkdir(parents=True, mode=0o700)
    print(out, flush=True)
    start = time.monotonic()
    report = {"status": "incomplete", "build": stamp, "model": None if args.scripted else MODEL,
              "requests": 0, "settings": vars(args), "observations": []}
    try:
        with private_game(out, start+args.max_seconds, args.record, opener=True) as game:
            Player(game, args, report).run()
        report["status"] = "passed"
    except (Exception, KeyboardInterrupt) as exc:
        report["error"] = type(exc).__name__+": "+str(exc)[:350]
    finally:
        report["seconds"] = round(time.monotonic()-start, 1)
        (out/"report.json").write_text(json.dumps(report, indent=2)+"\n")
        print(json.dumps({k: v for k, v in report.items() if k != "observations"}))
    return int(report["status"] != "passed")


if __name__ == "__main__":
    sys.exit(main())
