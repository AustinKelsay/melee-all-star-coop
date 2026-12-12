#!/usr/bin/env bash
# Cover all fighter slots across independent seeded openers on private loopback.
set -euo pipefail
cd "$(dirname "$0")/../.."
disc=${1:-${MELEE_DISC:-.local/disc.iso}}
log=$(mktemp .local/arena/roster.XXXXXX)
echo "Roster summary: $log"
for spec in easy-1 normal-2 hard-3 veryhard-4 easy-6 normal-7 hard-9 veryhard-11 \
            easy-25 normal-28 hard-32 veryhard-46 easy-1178; do
    COOP_CLASSIC=13-$spec tools/arena/test.sh "$disc" classic | tee -a "$log"
done
python3 - "$log" <<'PY'
from pathlib import Path
import re
import sys

rows = re.findall(r'^PASS .* stage (\d+) pair (\d+) (\d+) level (\d+)$', Path(sys.argv[1]).read_text(), re.M)
if (sorted(int(f) for _, a, b, _ in rows for f in (a,b)) != list(range(26))
        or {int(s) for s, *_ in rows} != {3, 8, 28, 31} or {int(row[3]) for row in rows} != {1, 3, 5, 7}):
    raise SystemExit('Missing roster, stage or difficulty coverage')
print('PASS all 26 opponent slots, four opening stages and all four starting levels')
PY
