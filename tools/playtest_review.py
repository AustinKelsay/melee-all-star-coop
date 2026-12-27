"""Local evidence, comparable frame checks, opt-in visual review and issue history."""
from collections import Counter
import json
import os
from pathlib import Path
import re
import subprocess
from statistics import median

from mistral_playtest import MODEL, ask

SCREENS = ("home options collection practice career medals history skies trophies zoom online host "
           "join roster cancel rules team encounters").split()
SIZES = {1152: 648, 800: 600}
KINDS = ("duplicate", "redundant", "misleading", "obsolete", "no-effect", "overlap", "blur", "spacing", "stretch")
LEVELS = ("high", "medium", "low")


def read(path):
    return json.loads(path.read_text()) if path.is_file() else {}


def relative(path, directory):
    return os.path.relpath(path, directory) if path else None


def approved_frames(folder):
    return [folder/"tour"/f"{w}-{screen}.png" for w in SIZES for screen in SCREENS]


def approve(folder, pointer):
    if (read(folder/"tour/report.json").get("status") != "passed"
            or not all(p.is_file() for p in approved_frames(folder))):
        raise ValueError("Only a completed two-size tour can be approved")
    pointer.write_text(folder.name+"\n")


def pixels(path, width):
    raw = subprocess.check_output(["magick", str(path), "-colorspace", "gray", "-depth", "8", "gray:-"], timeout=8)
    if len(raw) != width*SIZES[width]:
        raise ValueError("Unexpected image dimensions")
    return raw


def compare(before, after, width, screen):
    # Exclude moving characters, floating hearts and randomized seed/VS text.
    height = SIZES[width]
    if before == after:
        return 0., 0.
    region = {"home": (0,.04,.49,1), "trophies": (0,.08,.31,1), "zoom": (0,.08,.31,1),
              "roster": (.15,0,.85,.51), "cancel": (.15,0,.85,.51)}.get(screen, (0,0,1,1))
    left, top, right, bottom = region
    changed = old_edges = new_edges = n = 0
    for y in range(int(top*height),int(bottom*height),2):
        if screen in ("rules","team","encounters") and .14 < y/height < .27:
            continue
        for i in range(y*width+int(left*width)+1, y*width+int(right*width),2):
            n += 1
            changed += abs(before[i]-after[i])>45
            old_edges += abs(before[i]-before[i-1])>52
            new_edges += abs(after[i]-after[i-1])>52
    return round(changed*100/n,2), round((old_edges-new_edges)*100/max(old_edges,1),2)


def option_issue(before, after, restored, width):
    # The Items value sits in the right half of the highlighted second row.
    # Compare with the same row highlighted so the cursor cannot fake an edit.
    def delta(other):
        return sum(abs(before[i]-other[i]) > 65
                   for y in range(int(.325*SIZES[width]), int(.41*SIZES[width]))
                   for i in range(y*width+int(.56*width), y*width+int(.82*width)))
    changed = delta(after)
    if changed < 25:
        return "no-effect"
    if delta(restored) > changed/2:
        return "restore"
    return None


def audit_group(paths, sheet):
    subprocess.run(["magick","montage",*map(str,paths),"-background","#222","-tile","2x",
                    "-geometry","672x504>+3+3","-depth","8",str(sheet)], check=True, timeout=20)
    prompt = (f"Review these {len(paths)} related game screenshots, numbered from 1 left to right then down. "
              "Inspect labels, control prompts, menu structure, pointless confirmations, confusing duplicates, "
              "old controls, clipping, spacing, blur or stretching. Do not mistake a changed selection or repeated "
              "view for a duplicate. Only flag a concrete visible issue. Cite the actual words or region and "
              "suggest a change. Return JSON only, a list of at most four objects with exactly three fields: "
              "screen (integer), kind (one of "+", ".join(KINDS)+"), note (short sentence under 240 characters). "
              "If there are no clear issues return [].")
    raw = ask(sheet, prompt, 75)
    items = json.loads(raw.strip().removeprefix("```json").removeprefix("```").removesuffix("```"))
    if not isinstance(items,list) or len(items)>4:
        raise ValueError("Expected a short list")
    for item in items:
        if (not isinstance(item,dict) or set(item)!={"kind","screen","note"} or item["kind"] not in KINDS
                or type(item["screen"]) is not int or not 1 <= item["screen"] <= len(paths)
                or not isinstance(item["note"],str) or not 1 <= len(item["note"]) <= 320):
            raise ValueError("Invalid review item")
    return items


def captures(directory):
    # Only private renderer screenshots. Never recurse through mounted game data.
    return [p for p in sorted([*directory.glob("*.png"), *directory.glob("arena/play.*/*.png")])
            if p.is_file() and not p.is_symlink() and p.resolve().is_relative_to(directory.resolve())]


def audit(out, paths, limit):
    dest = out/"audit"
    dest.mkdir(exist_ok=True)
    calls = 0
    for i in range(0,len(paths),4):
        group = paths[i:i+4]
        sheet = dest/f"{i//4:02}.png"
        names = [relative(p,out) for p in group]
        record = sheet.with_suffix(".json")
        old = read(record)
        if old.get("frames")==names and "items" in old:
            continue
        if calls >= limit:
            break
        calls += 1
        print("Reviewing", *names, flush=True)
        info = {"frames":names, "model":MODEL}
        try:
            info["items"] = audit_group(group, sheet)
        except (ValueError, RuntimeError, subprocess.SubprocessError, OSError) as e:
            info["error"] = type(e).__name__
        record.write_text(json.dumps(info,indent=2)+"\n")


def md(text):
    return re.sub(r'([\\`*_[\]<>|])', r'\\\1', " ".join(str(text).split()))


class Review:
    def __init__(self, out):
        self.out, self.issues = out, []
        self.meta = read(out/"session.json")
        self.cases, self.comparisons, self.notes = [], [], []
        self.known = set()
        for file in out.parent.glob("*/summary.json"):
            if file.parent != out and file.parent.name < out.name:
                self.known.update(i["key"] for i in read(file).get("issues", []))

    def flag(self, screen, kind, severity, detail, frame=None, other=None, source="check"):
        key = f"{re.sub(r'soak-[0-9]+', 'soak', screen)}/{kind}"
        history = "recurring" if key in self.known else "new"
        self.known.add(key)
        self.issues.append(dict(key=key, screen=screen, kind=kind, severity=severity, detail=detail,
                                frame=relative(frame,self.out), other=relative(other,self.out),
                                source=source, history=history))

    def scenario(self, name):
        d = self.out/name
        status, info = read(d/"status.json"), read(d/"report.json")
        shots = captures(d)
        case = {**status, **info, "case":name, "frames":[relative(p,self.out) for p in shots]}
        case["status"] = status.get("status", info.get("status","missing"))
        if case["status"] == "passed" and info.get("status") == "incomplete":
            case["status"] = "incomplete"
        if name == "campaign" and case["status"] == "passed" and (
                info.get("outcome") not in ("victory", "defeat") or not info.get("fights") or
                (self.meta.get("options", {}).get("live") and not info.get("model"))):
            case["status"] = "missing"
            status["error"] = "Missing campaign result or player evidence"
        self.cases.append(case)
        if self.meta.get("options",{}).get("live") and name in ("green","trophies","partner","hard") and not info.get("model"):
            case["status"] = "missing"
            status["error"] = "Missing blind player evidence"
        if name in ("green", "partner", "hard", "trophies") and info.get("model"):
            for n, step in enumerate(info.get("observations", [])):
                text = step["seen"]
                if re.search(r"\b(unclear|misleading|ambiguous|confusing(?:ly)?|clipped|overlap|redundant|inconsistent)\b",text,re.I):
                    self.flag(name, "confusing", "low", text,
                              d/info["decision_frames"][n] if info.get("decision_frames") else next(d.glob(f"{n:02}-choice.png"), None), source="player")
        if case["status"] != "passed":
            log = (d/"run.log").read_text(errors="replace").strip() if (d/"run.log").exists() else ""
            detail = info.get("error") or (log.splitlines()[-1][:320] if log else status.get("error","Missing evidence"))
            if "Timeout" in status.get("error", ""):
                detail = status["error"]
            if case["status"] == "missing":
                detail = status.get("error", "Missing evidence")
            if case.get("model") and "TimeoutExpired" in detail and ("opencode" in detail or MODEL in detail):
                self.flag(name,"model-timeout","medium","Mistral timed out before finishing this attempt.",
                          max(shots,key=lambda p:p.stat().st_mtime) if shots else None, source="inference")
                return shots
            if case.get("model") and ("Mistral" in detail
                                      or "Invalid action or observation" in detail):
                self.flag(name, "model-response", "medium", detail,
                          max(shots,key=lambda p:p.stat().st_mtime) if shots else None, source="inference")
                return shots
            player = "Model blocked" in detail or "stuck" in detail or "not reached" in detail or "without meeting" in detail
            kind = "navigation" if player else "timeout" if "Timeout" in detail else "incomplete"
            if "Combat stalled" in detail:
                kind = "stalled"
            elif "launcher exited" in detail or any(word in detail for word in ("segmentation fault","SIGSEGV","core dumped")):
                kind = "crash"
            self.flag(name, kind, "medium" if player else "high",detail,
                      max(shots,key=lambda p:p.stat().st_mtime) if shots else None)
        return shots

    def visuals(self, reference):
        for w in SIZES:
            paths = [self.out/"tour"/f"{w}-items-{state}.png" for state in ("before","after","restored")]
            if all(p.exists() for p in paths):
                issue = option_issue(*(pixels(p,w) for p in paths),w)
                if issue:
                    self.flag(f"{w}-items-before", issue, "medium",
                              "Check the Items value after right and left on the same row.",
                              paths[0], paths[1 if issue=="no-effect" else 2], "visual")
                else:
                    self.notes.append(f"Items visibly changed and returned to its initial value at {w} px.")
        if not reference:
            self.notes.append("No approved reference. Pixel comparison skipped.")
            return
        if reference == self.out:
            raise ValueError("The current session cannot be its own reference")
        self.notes.append("Compared with "+reference.name+". Menu selection, layout and sharpness are checked at each size.")
        for path in approved_frames(self.out):
            other = reference/"tour"/path.name
            w, screen = path.stem.split("-",1)
            try:
                if not (path.is_file() and other.is_file()):
                    raise ValueError("Missing screenshot")
                width = int(w)
                changed, softness = compare(pixels(other,width), pixels(path,width), width, screen)
                self.comparisons.append(dict(frame=relative(path,self.out), other=relative(other,self.out),
                                             changed=changed, edge_loss=softness))
                if softness > 20 or changed > 3:
                    self.flag(path.stem,"blur" if softness>20 else "layout","medium",
                              f"{changed}% changed pixels. Sharp edge count changed by {-softness:+g}%. Inspect both frames.",
                              path,other,"visual")
            except (ValueError,subprocess.SubprocessError) as e:
                self.flag(path.stem,"missing","high",str(e),path if path.exists() else None)

    def reviews(self, paths, enabled, limit):
        if enabled:
            audit(self.out, paths, limit)
        if not (self.out/"audit").is_dir():
            return
        covered = set()
        for file in sorted((self.out/"audit").glob("*.json")):
            group = read(file)
            if "items" not in group:
                self.flag("audit-"+file.stem,"unread","medium",group.get("error","No review"),source="model")
                continue
            covered.update(group["frames"])
            for item in group["items"]:
                frame = self.out/group["frames"][item["screen"]-1]
                scenario = frame.relative_to(self.out).parts[0]
                label = scenario+"/"+re.sub(r"^\d{2}-","",frame.stem)
                self.flag(label,item["kind"],"low" if item["kind"] in ("redundant","spacing") else "medium",
                          item["note"],frame,file.with_suffix(".png"),"model")
        missing = [p for p in paths if relative(p,self.out) not in covered]
        self.notes.append(f"Mistral reviewed {len(paths)-len(missing)} of {len(paths)} captured frames. "
                          "Verify suggestions against the originals.")
        if missing:
            self.flag("audit","coverage","medium",f"{len(missing)} unreviewed frames. Resume with --review {self.out.name} --live --audit.",
                      missing[0],source="coverage")

    def timings(self):
        requests = []
        for name in [*self.meta["cases"], "audit"]:
            log = self.out/name/"inference.jsonl"
            if log.is_file():
                requests.extend(json.loads(line) for line in log.read_text().splitlines() if line)
        if requests:
            elapsed = [r["seconds"] for r in requests]
            timeouts = sum(r["status"]=="timeout" for r in requests)
            suffix = "" if timeouts == 1 else "s"
            self.notes.append(f"Mistral made {len(requests)} requests, {timeouts} timeout{suffix}. "
                              f"Median {median(elapsed):.2f} s, slowest {max(elapsed):.2f} s.")
            if (self.out/"audit/inference.jsonl").is_file():
                self.notes.append("[Screenshot review timings](audit/inference.jsonl)")

    def write(self):
        self.issues.sort(key=lambda x: LEVELS.index(x["severity"]))
        data = dict(session=self.meta, cases=self.cases, issues=self.issues, comparisons=self.comparisons, notes=self.notes)
        summary = self.out/"summary.json"
        draft = summary.with_suffix(".tmp")
        draft.write_text(json.dumps(data,indent=2)+"\n")
        draft.replace(summary)
        lines = ["# Last Heart playtest", "", f"Build `{self.meta.get('build','unknown')}` · {self.out.name}", ""]
        passed = sum(c["status"]=="passed" for c in self.cases)
        lines += [f"**{passed} of {len(self.cases)} checks passed** · {len(self.issues)} {'finding' if len(self.issues)==1 else 'findings'} · "
                  f"{len(self.comparisons)} visual comparisons", "", *self.notes, "", "## Findings", ""]
        if not self.issues:
            lines.append("No findings in the checks that ran.")
        for i in self.issues:
            case = i["screen"].split("/")[0]
            if (self.out/"tour"/(case+".png")).exists():
                case = "tour"
            links = " ".join(f"[{label}]({i[k]})" for k,label in (("frame","Screenshot"),("other","Context"))
                             if i[k])
            steps = f"[Steps](#case-{case})" if any(c["case"] == case for c in self.cases) else ""
            lines += [f"### {i['severity'].title()} · {i['history']} · {i['source']} · {md(i['screen'])} · {i['kind']}",
                      "", md(i["detail"]), "", f"{links} {steps}", ""]
        attempts = [c for c in self.cases if c["case"].startswith("soak-")]
        if attempts:
            lines += ["", "## Repeated fights", "", "| Attempt | Fighter | Difficulty | Seed | Outcome | Attack inputs | Movement inputs |",
                      "|---|---|---|---|---|---|---|"]
            for c in attempts:
                inputs = ", ".join(k for k,n in c.get("p1_input_frames",{}).items() if n) or "unverified"
                movement = ", ".join(k.replace("_", " ") for k,n in c.get("p1_movement_frames",{}).items() if n) or "—"
                lines.append(f"| {c['case']} | {c.get('fighter','—')} | {c.get('difficulty','—')} | "
                             f"{c.get('seed','—')} | {c.get('outcome',c['status'])} | {inputs} | {movement} |")
            repeat = Counter(i["key"] for i in self.issues if i["key"].startswith("soak/"))
            lines.extend(f"- {k} appeared {n} times." for k,n in repeat.items() if n>1)
        lines += ["", "## Sessions and reproduction", ""]

        for c in self.cases:
            name = c["case"]
            d = self.out/name
            lines += [f'<a id="case-{name}"></a>', f"### {name} · {c['status']} · {c.get('seconds',0)} s", ""]
            options = self.meta.get("options", {})
            check = "soak --attempts "+str(int(name[5:])) if name.startswith("soak-") else name
            live = " --live" if c.get("model") or (options.get("live") and (name.startswith("soak-") or name == "campaign")) else ""
            decisions, seconds = options.get("decisions",14), options.get("seconds",240)
            if name=="campaign":
                decisions = options.get("campaign_decisions", decisions)
                seconds = options.get("campaign_seconds", seconds)
            lines += [f'`make playtest PLAYTEST_ARGS="--checks {check}{live} --decisions {decisions} --seconds {seconds}"`', ""]
            if name in ("victory","hearts"):
                lines.append("Assisted starting state. No career credit.")
            if name in ("green","hard","partner","trophies"):
                from playtest_sessions import GOALS
                lines += [GOALS[name], ""]
            if c.get("outcome"):
                lines += [f"{c.get('fighter')} · outfit {c.get('color')} · {c.get('difficulty')} · seed {c.get('seed')} · "
                          f"{c['outcome']} · {c.get('matching_replays')} matching recordings", ""]
            if name=="campaign" and c.get("fights"):
                lines += [f"{c['cleared']} of {c['length']} fights cleared · Continues used {c['continues']}", "",
                          "| Scene | Fight | Opponent | Result | Sanctuary |",
                          "|---|---|---|---|---|"]
                for row in c["fights"]:
                    rest = row.get("choice","—")
                    if "remaining" in row:
                        rest += (f" · {row['damage']}% → {row['carry']}% · "
                                 f"{row['rest_hearts']} → {row['remaining']} Hearts")
                        if len(row.get("heart_choices", [])) == 1:
                            rest += " · test strategy"
                    if "rush" in row:
                        rest = (f"Target Rush {row['targets_broken']}/5 · {row['arrival_hearts']} → "
                                f"{row['rest_hearts']} Hearts · {rest}")
                    outcome = row["outcome"]
                    if row.get("first_guard_frame") is not None:
                        outcome += f" · Shield input frame {row['first_guard_frame']}"
                    if row.get("attack_verified") is False:
                        outcome += " · Opening KO · attack untested"
                    lines.append(f"| {row['scene']} | {row['fight']} | {row.get('opponent','—')} | "
                                 f"{outcome} | {rest} |")
                lines.append("")
            if c.get("model"):
                lines += [f"{c['model']} · {c.get('requests')} requests", ""]
            links = [f"[{label}]({name}/{file})" for file,label in
                     (("run.log","Log"),("inputs.jsonl","Key timings"),("inputs.txt","Keys"),
                      ("decisions.jsonl","Decisions"),("inference.jsonl","Model timings"),("gameplay.mp4","Video"),("report.json","Details"))
                     if (d/file).exists()]
            lines += [" · ".join(links), ""]
            for item in c.get("observations",[]) if c.get("model") else []:
                lines.append(f"- **{md(item['action'])}** {md(item['seen'])}")
            lines += [""," · ".join(f"[{Path(p).stem}]({p})" for p in c["frames"]),""]
        if self.comparisons:
            lines += ["## Visual checks", "", "| Screen | Reference | Changed pixels | Edge loss |","|---|---|---:|---:|"]
            lines += [f"| [{Path(v['frame']).stem}]({v['frame']}) | [Before]({v['other']}) | {v['changed']}% | {v['edge_loss']}% |" for v in self.comparisons]
        (self.out/"report.md").write_text("\n".join(lines)+"\n")


def summarize(out, reference=None, enabled=False, limit=40):
    report = Review(out)
    if not report.meta.get("cases"):
        raise ValueError("Missing session manifest or no checks selected")
    paths = []
    for case in report.meta["cases"]:
        shots = report.scenario(case)
        if case == "tour":
            report.visuals(reference)
            expected = approved_frames(out)
            paths.extend(p for p in expected if p in shots)
            paths.extend(p for p in shots if p not in expected)
        else:
            paths.extend(shots)
    if enabled:
        report.notes.append("Model review in progress. Unreviewed frames have not passed inspection.")
        report.write()
        report.notes.pop()
    report.reviews(paths,enabled,limit)
    report.timings()
    report.write()
    print(out/"report.md", flush=True)
    return int(any(c["status"]!="passed" for c in report.cases)
               or any(i["kind"] in ("coverage","missing") for i in report.issues))
