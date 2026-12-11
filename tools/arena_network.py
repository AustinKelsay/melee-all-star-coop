"""Impair only the disposable Arena network namespace and validate its evidence."""
import json
import os
import re
import subprocess
import sys

# One way in ms, jitter in ms, independent per-packet loss in percent.
PROFILES = {"regional": (20, 3, 0.5), "rough": (40, 8, 1)}


def verify(directory, profile, *, matches=2, legs=2):
    if profile not in PROFILES:
        raise ValueError(f"Unknown network profile {profile}")
    delay, jitter, loss = PROFILES[profile]
    caps = dict(line.split() for line in (directory / "caps").read_text().splitlines())
    if not {"CapEff:", "CapBnd:"} <= caps.keys() or any(int(v, 16) for v in caps.values()):
        raise ValueError("Expected unprivileged game processes")

    def read_queue(name):
        queue, = json.loads((directory / name).read_text())
        options = queue.get("options", {})
        if (queue.get("kind") != "netem" or options.get("seed") != 42
                or options.get("delay", {}).get("delay") != delay / 1000
                or options.get("delay", {}).get("jitter") != jitter / 1000
                or options.get("loss-random", {}).get("loss") != loss / 100):
            raise ValueError("Network settings disagree with the requested profile")
        return queue

    before, after = read_queue("before.json"), read_queue("after.json")
    if not before.get("handle") or before["handle"] != after.get("handle"):
        raise ValueError("Network queue changed during play")
    sent = after.get("packets", 0) - before.get("packets", 0)
    drops = after.get("drops", 0) - before.get("drops", 0)
    if sent <= 0 or drops <= 0:
        raise ValueError("No evidence of both traffic and packet loss")

    medians = []
    for peer in ("0", "1"):
        log = (directory / peer / "output").read_text(errors="replace")
        observed = re.findall(r"netplay summary: mode direct .*?ping p50 (\d+) p95 ", log)
        if len(observed) != matches:
            raise ValueError(f"Missing match ping on peer {peer}")
        medians.extend(map(int, observed))
    # Allow the per-direction jitter plus a little local scheduling time.
    if any(abs(ms - legs * delay) > legs * jitter + 5 for ms in medians):
        raise ValueError(f"Game ping inconsistent with {profile} link: {medians}")
    return (f"{profile} link, {sent} packets sent, {drops} drops, "
            f"match medians {min(medians)}–{max(medians)} ms")


def start(profile, command):
    delay, jitter, loss = PROFILES[profile]
    subprocess.run(["tc", "qdisc", "add", "dev", "lo", "root", "netem",
                    "delay", f"{delay}ms", f"{jitter}ms", "loss", f"{loss}%",
                    "seed", "42"], check=True)
    os.execvp("setpriv", ["setpriv", "--no-new-privs", "--bounding-set=-all",
                          "--inh-caps=-all", "--ambient-caps=-all", *command])


if __name__ == "__main__":
    if sys.argv[0] != "/network.py" or os.getenv("COOP_NETNS") != "isolated":
        sys.exit("Use tools/arena/test.sh inside its isolated Arena room")
    if sys.argv[1] not in PROFILES:
        sys.exit(f"Unknown network profile {sys.argv[1]}")
    start(sys.argv[1], sys.argv[2:])


def rollback_evidence(logs, games):
    counts = []
    for log in logs:
        matches = re.findall(r"netplay summary: mode direct .*?rollbacks (\d+) max-rollback (\d+) .*?desyncs 0 result completed", log)
        if len(matches) != games:
            raise ValueError("Missing clean rollback summaries")
        counts.extend((int(n), int(depth)) for n, depth in matches)
    if len(logs) != 2 or not any(n and depth for n, depth in counts):
        raise ValueError("No observed rollback across two peers")
    return f"{sum(n for n, _ in counts)} rollbacks, deepest {max(d for _, d in counts)} frames"
