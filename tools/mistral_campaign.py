"""One private Classic Run. Only confirmed results advance the test."""
import json
import re
import time

import full_classic
from arena_replay import session_log
from mistral_playtest import Player, menu_settled, replay_pair, verify_replays
from records import FIGHTERS


def result(log):
    if "sanctuary: visit " in log:
        return "sanctuary"
    if "coop: victory" in log and "Last Heart game page 9\n" in log:
        return "victory"
    if "coop: defeat" in log:
        if "Last Heart game page 10\n" in log:
            return "continue"
        if "Last Heart game page 11\n" in log:
            return "defeat"
    return None


def check_departure(choice, damage, hearts, carry, balance):
    spend = choice == "heal"
    if (choice not in ("heal", "save") or spend > hearts or balance != hearts-spend or
            carry != (0 if spend else damage)):
        raise ValueError(f"{choice} at {damage}% with {hearts} Hearts left {carry}% and {balance} Hearts")


def sanctuary_plan(damage, hearts, fights_left, *, boss=False):
    """Private Solo strategy, using confirmed carryover after any Blitz adjustment."""
    if not hearts or not damage:
        return ("save",), "Choose save to leave Sanctuary without spending a Heart."
    if damage >= 100:
        return ("heal",), "Choose heal to clear dangerous triple-digit damage before the next fight."
    if hearts >= fights_left:
        return ("heal",), "Choose heal now. There are enough Hearts for every remaining fight."
    if damage < 50:
        return ("save",), "Choose save to conserve Hearts while damage is low."
    if damage >= 70 and boss:
        return ("heal",), "Choose heal before the boss, even if it costs the last Heart."
    if damage >= 70 and hearts > 1:
        return ("heal",), "Choose heal to clear high damage while keeping a Heart in reserve."
    return ("heal","save"), (
        "Choose heal to spend one Heart and clear P1 damage, or save to carry that damage forward. "
        "High damage makes a knockout easier. Weigh that risk against the number of fights remaining.")


class Campaign(Player):
    """Normal, Short. A portal consumes a scene number, a continue consumes an attempt."""
    length = 7

    def confirmed(self, marker):
        return all(marker in session_log(self.room/seat) for seat in ("0","1"))

    def recorded(self, scene):
        self.game.wait(lambda: all((self.room/s/f"Encounter-{scene:03}.slp").is_file()
                                   for s in ("0","1")), f"Missing replay pair for scene {scene}")
        # Both private clients write their netplay summaries to the host log.
        if self.current_log().count("desyncs 0 result completed") != 2:
            raise ValueError(f"Missing clean finish for scene {scene}")

    def rush_sample(self):
        # Ignore a trailing line while the private host is still writing it.
        log = self.current_log().rpartition("\n")[0]
        _, marker, line = log.rpartition("rush: ")
        if not marker:
            return None
        frame, x, y, tx, ty, home, broken, status, hearts = line.split("\n",1)[0].split()
        return (int(frame), float(x), float(y), int(tx), int(ty), float(home),
                int(broken), status, int(hearts))

    def target_rush(self, row, visit, hearts):
        sample = self.rush_sample()
        if not sample:
            return hearts
        g = self.game
        row["arrival_hearts"] = hearts
        g.snap(f"scene-{row['scene']+1:03}-targets")
        start = sample[0]
        last_jump = -30
        previous_x = None
        marker = None
        while True:
            frame, x, y, tx, ty, home, broken, status, balance = sample
            if frame-start > 1350:
                raise TimeoutError("Target Rush movement stalled")
            done = status in ("cleared","expired")
            if done and marker is None:
                if balance != hearts + (status == "cleared") or (status == "cleared") != (broken == 5):
                    raise ValueError("Unexpected Target Rush reward")
                marker = f"rush result visit {visit} {status} hearts {balance}\n"
                g.wait(lambda: self.confirmed(marker), "Both clients must confirm Target Rush", 8)
                row.update(rush=status, targets_broken=broken, rest_hearts=balance)

            dx = (home if done else tx) - x
            # A dash can slide through the pickup ring during inference.
            # Coast to a stop before capturing the new balance.
            if done and abs(dx) <= 16 and 0 <= y < 5 and x == previous_x:
                break

            def moved():
                current = self.rush_sample()
                return current if current and current[0] > frame else None

            # Jump before the dash carries us past a high target. Hold through
            # jump squat in game frames, then steer in the air.
            if not done and ty > 20 and abs(dx) <= 32 and y < 5 and frame-last_jump >= 20:
                last_jump = frame
                g.tap("h", 2, combat=True, until=lambda: (s := moved()) and s[0] >= frame+12)
            else:
                key = ("d" if dx > 0 else "a") if abs(dx) > (16 if done else 9) else ""
                g.tap(key, .08, combat=True)
            previous_x = x
            sample = g.wait(moved, "Target Rush sample", 5)
        g.wait(lambda: menu_settled(self.current_log(), marker), "Target Rush HUD", 15)
        return row["rest_hearts"]

    def walk_to_portal(self, exit_line):
        # A fixed number of taps stops short on a slow display. Budget
        # simulation frames separately from the wall-clock stall limit.
        deadline = time.monotonic() + 35
        start = None
        while True:
            log = self.current_log()
            if exit_line in log:
                return
            frame = max(map(int, re.findall(r"online frame (\d+) wall", log)), default=0)
            if start is None:
                start = frame
            if frame - start >= 480 or time.monotonic() >= deadline:
                raise TimeoutError(f"Sanctuary portal not reached after {frame-start} frames")
            self.game.tap("d", .28, combat=True)

    def rest(self, row, visit, damage):
        g = self.game
        scene, fight = row["scene"]+1, row["fight"]
        marker = f"sanctuary: visit {visit} before fight {fight+1} hearts "
        match = re.search(marker+r"(\d+)", self.current_log())
        if not match or not self.confirmed(match[0]):
            raise ValueError("Missing or inconsistent Sanctuary visit")
        hearts = int(match[1])
        self.offset += match.start()
        g.wait(lambda: menu_settled(self.current_log(), "sanctuary: movement ready"),
               "Playable Sanctuary", 75)
        hearts = self.target_rush(row, visit, hearts)
        row.update(rest_hearts=hearts, damage=damage)
        # The private Solo route uses Captains and a Boss finale.
        boss = full_classic.milestone(fight+1) or fight+1 == self.length
        choices, goal = sanctuary_plan(damage, hearts, self.length-fight, boss=boss)
        row["heart_choices"] = choices
        choice = self.choose("sanctuary", goal + " The controller handles pickup and portal movement. "
                             "No key labels are needed.", choices, expected_hearts=hearts)["action"]
        row["choice"] = choice
        if choice == "heal":
            g.tap("f")
            # Capture the visible result, not the first frame of the countdown.
            def healed():
                after = self.current_log().partition("sanctuary: votes 1 1 ")[2]
                return menu_settled(after, "sanctuary: HUD P1 0\n")
            g.wait(healed, "Heart pickup and settled damage meter", 30)
            g.snap(f"scene-{scene:03}-healed")
        # P1 spawns at the Heart. Run right and release as soon as the
        # installed stage accepts the portal, before the next battle loads.
        exit_line = f"sanctuary: portal visit {visit}, next fight {fight+1}"
        self.walk_to_portal(exit_line)
        g.wait(lambda: self.confirmed(exit_line), "Confirmed portal exit", 12)
        departure = g.wait(lambda: re.search(r"coop: next A (\d+) B \d+ hearts (\d+)", self.current_log()),
                           "Missing Sanctuary balance")
        carry, balance = map(int, departure.groups())
        check_departure(choice, damage, hearts, carry, balance)
        self.recorded(scene)
        plan, states, inputs = replay_pair(self.room, self.fighter, self.color, scene)
        first = min(f for f,p in states if p==0)
        if plan[0]!=85 or states[first,0].damage!=damage or not any(
                v[0]>.6 for (f,p),v in inputs.items() if p==0):
            raise ValueError("Sanctuary replay missing stage, carried damage or portal movement")
        for side in ("0","1"):
            log = session_log(self.room/side).partition(marker)[2]
            if departure[0] not in log or ("sanctuary: votes 1 1 " in log)!=(choice=="heal"):
                raise ValueError(f"Seat {side} disagreed on Heart use")
        row.update(carry=carry, remaining=balance, portal_scene=scene)
        self.report["matching_replays"] += 2
        return carry, balance

    def run(self):
        g = self.game
        self.room = g.path.parents[1]
        rows = []
        self.report.update(length=self.length, fights=rows, matching_replays=0, cleared=0, continues=0)
        self.fighter, self.color = self.start(self.length)
        self.report.update(fighter=FIGHTERS[self.fighter], color=self.color)
        scene, fight, damage, hearts = 1, 1, 0, 2
        retry = None
        while True:
            pattern = (f"classic: seed {self.report['seed']} game {scene} fight {fight}/{self.length} "
                       r"stage (\d+) pair (\d+) (\d+) level (\d+) hearts (\d+)")
            plan = g.wait(lambda: re.search(pattern, g.log()), f"Expected fight {fight} in scene {scene}", 75)
            stage, rival, _, level, count = map(int, plan.groups())
            if count != hearts or (retry and retry != plan.groups()):
                raise ValueError("Unexpected Heart balance or changed retry matchup")
            row = dict(scene=scene, fight=fight, hearts=hearts, opponent=FIGHTERS[rival],
                       stage=stage, level=level, outcome="incomplete")
            rows.append(row)
            print(f"Classic fight {fight}/{self.length}, scene {scene}, {hearts} Hearts", flush=True)
            tactics = self.fight(scene, plan.start(), campaign=True)
            outcome = g.wait(lambda: result(self.current_log()), "No confirmed result screen", 60)
            self.recorded(scene)
            evidence = verify_replays(self.room, self.fighter, self.color, tactics, scene,
                                      allow_early_ko=not self.attack_sent)
            end = re.search(rf"coop: game {scene} port 0 stocks (\d+) sync \d+ percent (\d+)",self.current_log())
            # The final KO can leave the transient sync field one stock behind.
            # Compare the confirmed stock and percent on both seats below.
            if not end or not self.confirmed(plan[0]):
                raise ValueError(f"Missing agreement on scene {scene}")
            stocks, percent = map(int,end.groups())
            full_classic.confirmed_history(self.room)
            # High-% Blitz adds the same starting damage to both fighters.
            bonus = evidence["cpu_start_damage"]
            if (bonus not in (0,60) or evidence["start_damage"]!=damage+bonus or
                    (stage,FIGHTERS[rival],level)!=(evidence["stage"],evidence["opponent"],evidence["level"]) or
                    (evidence["end_stocks"], evidence["end_damage"]) != (stocks, percent) or
                    bool(stocks)!=(outcome in ("victory","sanctuary"))):
                raise ValueError(f"Replay disagrees with fight {fight} setup, carryover or result")
            row.update(evidence, outcome=outcome, percent=percent)
            self.report["matching_replays"] += 2
            self.report["cleared"] += bool(stocks)
            print(f"Scene {scene} confirmed {outcome} at {percent}%", flush=True)
            if outcome == "sanctuary":
                if fight >= self.length:
                    raise ValueError("Unexpected Sanctuary after finale")
                damage, hearts = self.rest(row, fight, max(0,percent-int(bonus)))
                fight += 1
                scene += 2
                retry = None
            else:
                time.sleep(1.2)
                g.snap(f"scene-{scene:03}-{outcome}")
                if outcome == "victory":
                    if fight != self.length:
                        raise ValueError("Early victory")
                    break
                if outcome == "defeat":
                    if self.report["continues"] != 2:
                        raise ValueError("Premature Game Over on Normal")
                    break
                if self.report["continues"] >= 2:
                    raise ValueError("Unexpected extra continue on Normal")
                self.choose("continue", "On CONTINUE? select Retry Fight to spend one continue and "
                            "try the same fight again. Do not restart the Run.", ("retry",))
                g.tap("f")
                g.wait(lambda: f"play: continue fight {fight} after game {len(rows)}" in self.current_log(),
                       "Retry failed", 15)
                self.report["continues"] += 1
                retry = plan.groups()
                scene += 1
                damage = 0
            print(json.dumps(row), flush=True)
        losses = len(rows) - self.report["cleared"]
        full_classic.verify_results(g.log(), losses, outcome == "victory")
        self.report["outcome"] = outcome
