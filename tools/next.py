"""Check the local ticket graph and print available work. Requires Python 3.9+."""

from graphlib import CycleError, TopologicalSorter
from pathlib import Path
import re
import sys


def available(root):
    tickets = {}
    dependencies = {}
    for path in sorted(root.glob("*/issues/*.md")):
        effort = path.parents[1].name
        number, _, slug = path.stem.partition("-")
        key = f"{effort}/{number}"
        if not re.fullmatch(r"[0-9]{2}", number) or not slug or key in tickets:
            raise ValueError(f"Invalid or duplicate ticket ID at {path}")
        title, _, body = path.read_text(encoding="utf-8").partition("\n")
        fields = dict(re.findall(r"^(Status|Blocked by|Type): (.+)$", body, re.M))
        status = fields.get("Status")
        blockers = fields.get("Blocked by")
        states = {"claimed", "resolved"}
        if "Type" in fields:
            states.add("open")
        else:
            states.update({"ready-for-agent", "ready-for-human", "needs-triage",
                           "needs-info", "wontfix"})
        if status not in states or not blockers or not title.startswith("# "):
            raise ValueError(f"Invalid title, status or dependencies in {path}")
        tickets[key] = (status, title[2:], path)
        refs = [] if blockers == "none" else [s.strip() for s in blockers.split(",")]
        dependencies[key] = [ref if "/" in ref else f"{effort}/{ref}" for ref in refs]

    if not tickets:
        raise ValueError(f"No tickets found in {root}")
    for key, refs in dependencies.items():
        for ref in refs:
            if ref not in tickets:
                raise ValueError(f"{key} has unknown blocker {ref}")
    TopologicalSorter(dependencies).prepare()
    for key, (status, title, path) in tickets.items():
        if status in {"open", "ready-for-agent", "ready-for-human"} and all(
            tickets[ref][0] == "resolved" for ref in dependencies[key]
        ):
            yield f"{title} [{status}]\n  {path.relative_to(root.parent)}"


if __name__ == "__main__":
    try:
        rows = list(available(Path(__file__).resolve().parents[1] / ".scratch"))
    except (OSError, CycleError, ValueError) as error:
        sys.exit(str(error))
    print("\n".join(rows) or "No unblocked tickets available.")
