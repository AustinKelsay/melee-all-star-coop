"""Local pad-driven Run setup. The game draws each page and sends one press at a time."""
import asyncio
import sqlite3

from . import modes

ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_."
LIVE_SETTINGS = {"fullscreen": (False, True), "volume": range(0, 101, 5), "chimes": (False, True)}
SETTINGS = {**LIVE_SETTINGS, "heavy_ai": ("auto", "on", "off"), "lan": (False, True)}
LABELS = {"chimes": "Menu & Run Sounds", "kind": "Players", "length": "Fights", "friendly_fire": "Team Attack",
          "walk": "Walk in Sanctuary", "partner_mode": "Partner Type", "heavy_ai": "Heavy AI",
          "lan": "LAN", "roster": "Fighter Select", "solo_scaling": "Solo Format",
          "practice_fight": "Practice Fight", "pro_speed": "Pro AI Speed"}


def title(key):
    return LABELS.get(key, key.replace("_", " ").title())


class GameLibrary:
    def __init__(self, controller):
        self.controller = controller
        self.page, self.row = "root", 0
        self.cfg = modes.default_config()
        self.kind = "solo"
        self.last_route = None
        self.history = []
        self.selection = None
        self.code = self.note = ""
        self.slot = self.cursor = 0
        self.codes_origin = ("root", 3)

    def go(self, page, row=0):
        self.page, self.row = page, row

    def load(self, config):
        self.cfg = modes.normalize_config(config)
        self.go("review")

    def favorites(self):
        return (self.controller.prefs["favorites"] + [{}, {}, {}])[:3]

    def fields(self):
        cfg = self.cfg
        if self.page in ("settings", "audio & display"):
            return SETTINGS if self.page == "settings" else LIVE_SETTINGS
        if self.page == "twists":
            return {twist: (False, True) for twist in modes.available_twists(cfg)}
        options = {**modes._RUN_FIELDS_V3, "kind": ("solo", "couch"), "mode": tuple(modes.MODES),
                   "partner_mode": ("none", "cpu", "pro"),
                   "partner_level": range(1, 10), "solo_scaling": modes.SOLO_SCALINGS,
                   "practice_fight": range(cfg["length"]+1)}
        if self.page == "rules":
            keys = ["stages", "rivals", "boss_mode", "pro_speed", "items", "friendly_fire",
                    "launch", "special", "goals", "walk"]
            if cfg["mode"] != "bossrush":
                keys += ["lineup", "finale"]
        else:
            keys = ["kind", "mode", "length", "difficulty"]
            if self.kind == "solo":
                keys += ["partner_mode"]
                if cfg["partner_mode"] == "none":
                    keys += ["solo_scaling"]
                else:
                    keys += ["partner"]
                    if cfg["partner_mode"] == "cpu":
                        keys += ["partner_level"]
            if not modes.true_solo(cfg, self.kind):
                keys += ["roster"]
            if modes.MODES[cfg["mode"]]["campaign"] == "classic":
                keys += ["practice_fight"]
        return {key: options[key] for key in keys}

    def value(self, key):
        if self.page in ("settings", "audio & display"):
            return self.controller.prefs[key]
        if self.page == "twists":
            return key in self.cfg["twists"]
        return self.kind if key == "kind" else self.cfg[key]

    def display(self, key):
        val = self.value(key)
        if key == "mode":
            return modes.MODES[val]["name"]
        if key == "partner":
            return modes.PARTNERS[val]
        if key == "practice_fight" and not val:
            return "Off"
        if isinstance(val, bool):
            return "On" if val else "Off"
        return modes.LABELS.get(key, {}).get(val, title(str(val)))

    def change(self, delta):
        fields = self.fields()
        key = list(fields)[self.row]
        choices, old = fields[key], self.value(key)
        if key == "volume":
            new = min(100, max(0, old+delta*5))
        else:
            new = choices[(choices.index(old)+delta) % len(choices)]
        if self.page in ("settings", "audio & display"):
            self.controller._save_prefs(**{key: new})
        elif self.page == "twists":
            chosen = set(self.cfg["twists"]) ^ {key}
            self.cfg["twists"] = [t for t in modes.TWISTS if t in chosen]
        elif key == "kind":
            self.kind = new
        elif key == "mode":
            self.cfg = modes.default_config(new)
        else:
            self.cfg = modes.normalize_config({**self.cfg, key: new})

    def history_rows(self):
        if not self.history:
            return [("Back to Career", "")]
        if self.page == "history":
            return [(r["runCard"]["modeName"], f"{r['wins']}/{r['length']}   {r['runCard']['outcome']}")
                    for r in self.history]
        cfg = self.history[self.index]["config"]
        rows = [("Replay Seed", "Solo" if self.history[self.index]["mode"] == "solo" else "Couch")]
        if modes.MODES[cfg["mode"]]["campaign"] == "classic":
            rows.append(("Practice Fight", f"<  {self.fight} / {cfg['length']}  >"))
        rows.append(("Back to Runs", ""))
        return rows

    def history_step(self, key):
        if not self.history:
            return "career" if key in ("a", "b") else None
        if key in ("up", "down"):
            self.row = (self.row + (1 if key == "down" else -1)) % len(self.rows())
        elif self.page == "history":
            if key == "b":
                return "career"
            if key == "a":
                self.index = self.row
                run = self.history[self.index]
                self.fight = min(run["wins"]+1, run["length"])
                self.go("run details")
        elif key == "b" or (key == "a" and self.row == len(self.rows())-1):
            self.go("history", self.index)
        else:
            run = self.history[self.index]
            if self.row == 1 and key in ("left", "right"):
                self.fight = 1+(self.fight-1+(1 if key == "right" else -1)) % run["length"]
            if key == "a":
                kind = "solo" if run["mode"] == "solo" else "couch"
                self.selection = kind, dict(run["config"], practice_fight=self.fight if self.row else 0)
                return "play"

    def rows(self):
        p = self.page
        if p in ("history", "run details"):
            return self.history_rows()
        if p in ("team", "rules", "twists", "settings", "audio & display"):
            return [(title(k), self.display(k)) for k in self.fields()]
        if p == "favorites":
            return [(f"Slot {i+1}", slot.get("name", "Empty")) for i, slot in enumerate(self.favorites())]
        if p == "slot":
            labels = ["Load Run", "Replace", "Delete"] if self.favorites()[self.slot] else ["Save Current Run"]
        elif p == "presets":
            labels = ["Daily Challenge", *map(title, modes.PRESETS)]
        elif p == "review":
            labels = ["Choose Fighters", "Players & Campaign", "Fight Rules", "Special Twists", "Run Codes"]
        elif p == "codes":
            labels = ["Enter Run Code", "Share Current Run", "Roll New Seed"]
        elif p in ("delete", "replace"):
            labels = ["Cancel", f"{title(p)} Slot {self.slot+1}"]
        elif p == "entry":
            return []
        else:
            labels = ["Custom Run", "Presets", "Favorites", "Run Codes", "Settings"]
        return [(label, "") for label in labels]

    def step(self, key):
        self.note = ""
        p, i = self.page, self.row
        if key == "history":
            from records import career_summary
            self.go("history")
            self.history = []
            try:
                self.history = career_summary(self.controller.records_root)["recentRuns"]
            except (sqlite3.Error, OSError, ValueError):
                self.note = "Could not load Career."
            return
        if key == "pause":
            self.go("audio & display")
            return
        if p in ("history", "run details"):
            return self.history_step(key)
        if key == "open":
            self.selection = None
            self.go("root")
            return
        if key == "b":
            if p == "audio & display":
                return "paused"
            if p == "root":
                return "close"
            page, row = {"team": ("review", 1), "rules": ("review", 2), "twists": ("review", 3),
                         "slot": ("favorites", self.slot), "delete": ("slot", 2), "replace": ("slot", 1),
                         "entry": ("codes", 0), "presets": ("root", 1), "favorites": ("root", 2),
                         "codes": self.codes_origin, "settings": ("root", 4)}.get(p, ("root", 0))
            self.go(page, row)
        elif p == "entry":
            if key in ("left", "right", "up", "down"):
                self.cursor = (self.cursor + dict(left=-1, right=1, up=-13, down=13)[key]) % len(ALPHABET)
            elif key == "a" and len(self.code) < 64:
                self.code += ALPHABET[self.cursor]
            elif key == "x":
                self.code = self.code[:-1]
            elif key.startswith("paste "):
                self.code = key[6:]
            elif key == "start":
                try:
                    self.load(modes.decode_run_code(self.code))
                    if self.cfg["partner_mode"] == "none":
                        self.kind = "solo"
                except ValueError:
                    self.note = "Invalid code. Check every letter and number."
        elif key in ("up", "down"):
            self.row = (i + (1 if key == "down" else -1)) % len(self.rows())
        elif p in ("team", "rules", "settings", "twists", "audio & display"):
            if key in ("left", "right", "a"):
                self.change(-1 if key == "left" else 1)
        elif key != "a":
            return
        elif p == "root":
            self.codes_origin = ("root", 3)
            self.go(("review", "presets", "favorites", "codes", "settings")[i])
        elif p == "review":
            if i == 0:
                self.selection = self.kind, dict(self.cfg)
                return "play"
            self.codes_origin = ("review", 4)
            self.go(("", "team", "rules", "twists", "codes")[i])
        elif p == "presets":
            self.load(list(modes.PRESETS.values())[i-1]() if i else modes.daily_challenge()["config"])
        elif p == "codes":
            if i == 0:
                self.code = "LHRUN."
                self.go("entry")
            elif i == 2:
                self.cfg["seed"] = modes.random_seed()
            else:
                if self.cfg["seed"] == "random":
                    self.cfg["seed"] = modes.random_seed()
                self.code = modes.encode_run_code(self.cfg, play_kind=self.kind)
                return "copy"
        elif p == "favorites":
            self.slot = i
            self.go("slot")
        elif p in ("slot", "replace", "delete"):
            slots = self.favorites()
            if p != "slot" and not i:
                self.go("slot")
            elif p == "slot" and slots[self.slot]:
                if i:
                    self.go("replace" if i == 1 else "delete")
                else:
                    self.load(slots[self.slot]["config"])
            else:
                slots[self.slot] = {} if p == "delete" else {"name": "", "config": self.cfg}
                self.controller._save_prefs(favorites=slots)
                self.go("favorites", self.slot)

    def panel(self, result, pad):
        if result in ("close", "play", "career", "paused"):
            return result
        rows = self.rows()
        start = max(0, self.row-4)
        text = [""]*18
        text[0] = "THE LAST HEART"
        text[1] = {"root": "RUN LIBRARY", "team": "PLAYERS & CAMPAIGN", "review": "CUSTOM RUN",
                   "entry": "ENTER RUN CODE", "rules": "FIGHT RULES"}.get(self.page, self.page.upper())
        if len(rows) > 5:
            text[1] += f"     {self.row+1} / {len(rows)}"
        for i, pair in enumerate(rows[start:start+5]):
            text[2+i*2:4+i*2] = pair
        text[15] = f"{modes.MODES[self.cfg['mode']]['name']}   /   {self.cfg['length']} fights   /   {modes.LABELS['difficulty'][self.cfg['difficulty']]}   /   {title(self.kind)}"
        text[16] = "Seed   "+self.cfg["seed"]
        if self.cfg["practice_fight"] and modes.MODES[self.cfg["mode"]]["campaign"] == "classic":
            text[16] = f"Practice fight {self.cfg['practice_fight']} only. No career credit."
        text[17] = "Stick   Move / Edit      A   Select      B   Back" if pad else "Arrows   Move / Edit      Enter   Select      Esc   Back"
        if self.page == "presets":
            text[16] = (modes.daily_challenge()["title"] if not self.row else
                        {"boss_rush": "Face the bosses in a short Run.",
                         "launch_party": "Big launches, light items and frequent special fights.",
                         "ironman_pro": "25 fights on Hard with Pro rivals."}[list(modes.PRESETS)[self.row-1]])
        elif self.page in ("history", "run details"):
            text[15:17] = ["No recorded Runs yet.", ""]
            if self.history:
                r = self.history[self.row if self.page == "history" else self.index]
                card = r["runCard"]
                text[15] = f"{r['modeLabel']}   /   {r['difficulty']}   /   Seed {r['seed']}"
                text[16] = " + ".join(r["fighters"])
                if self.page == "run details":
                    text[1] = f"{card['modeName']}   /   {card['outcome']}   /   {r['wins']} of {r['length']} won"
                    text[16] = ("Practice only. No career credit." if len(rows) == 3 and self.row == 1 else
                                "Replay starts at fight 1 with the recorded rules and seed.")
                    if not r["fighters"]:
                        text[12] = "No fighter stats in this record."
                    for i, seat in enumerate(("p1", "p2")):
                        s = r["teamStats"][seat]
                        if s["fighter"]:
                            text[12+i] = s["fighter"]+"    "+(
                                f"{s['kos']} KO    {s['dealt']}% dealt    {s['taken']}% taken    {s['deaths']} falls"
                                if s["fightsRecorded"] else "No stats recorded")
        elif self.page in ("settings", "audio & display"):
            text[15:17] = ["Display and sound changes apply immediately." if getattr(self.controller, "front", None)
                           else "Changes saved for the next launch.",
                           "AI and LAN apply to new sessions." if self.page == "settings" else "Saved automatically."]
        elif self.page == "team" and self.row == 1:
            text[16] = "Changing campaign resets this setup to its defaults."
        elif self.page == "entry":
            text[15:17] = [self.code, "Codes are case sensitive."]
            text[17] = ("A   Add    X   Erase    Y   Paste    Start   Check    B   Back" if pad else
                        "F   Add    X   Erase    Y   Paste    P   Check    G   Back")
        elif result == "copy":
            text[15:17] = [self.code, "Run Code includes the seed. Return to Custom Run to play."]
        if self.note:
            text[16] = self.note
        cursor = self.cursor if self.page == "entry" else self.row-start
        header = f"{result or 'show'} {min(5,len(rows))} {cursor}"
        return "\n".join([header, *(" ".join(line.splitlines()).replace("·", "/") for line in text)])+"\n"

    async def watch(self, root):
        action = root/"action"
        while True:
            if action.exists():
                device, _, key = action.read_text().partition(" ")
                action.unlink()
                try:
                    result = self.step(key)
                except OSError:
                    result = None
                    self.note = "Could not save. Check available disk space."
                tmp = root/"panel.tmp"
                tmp.write_text(self.panel(result, device == "pad"))
                tmp.replace(root/"panel")
            await asyncio.sleep(.01)
