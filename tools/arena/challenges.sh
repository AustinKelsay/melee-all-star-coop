#!/usr/bin/env bash
# Classic, Teamwork and Doubles goals on paired headless clients with real combat reports.
set -euo pipefail
cd "$(dirname "$0")/../.."
disc=${1:-${MELEE_DISC:-.local/disc.iso}}
check_goal() {
    local spec=13-hard-$1 goal=$2 expected=$3 log root
    log=$(mktemp .local/arena/goal.XXXXXX)
    COOP_CLASSIC=$spec tools/arena/test.sh "$disc" classic | tee "$log"
    root=$(sed -n 's/^Local classic logs: //p' "$log")
    for seat in 0 1; do
        if [[ $(grep '^challenge:' "$root/$seat/output") != "challenge: game 1 $goal $expected" ]]; then
            echo "Unexpected bonus on $spec seat $seat" >&2
            exit 1
        fi
    done
    echo "PASS $goal $expected"
}
miss='missed hearts 3 total 0'
won='earned hearts 4 total 1'
doubles() {
    # Two opponents out, but P2 gets the only credited hit and KO.
    check_goal 33811-curated-competitive-off-shuffle-doubles 'One-Two' "$won"
    check_goal 66990-curated-competitive-off-shuffle-doubles 'Split KOs' "$miss"
    check_goal 31485-curated-competitive-off-shuffle-doubles 'Tag Team' "$miss"
    check_goal 30526-curated-competitive-off-shuffle-doubles 'Full Credit' "$miss"
}
if [[ ${2:-} == doubles ]]; then doubles; exit; fi

# Same 300% Dream Land practice opener, different challenges.
check_goal 33811 'Stand Together' "$won"
check_goal 66990 'Guard P1' "$won"
check_goal 117782 'Guard P2' "$won"
check_goal 31485 'Light Feet' "$won"
check_goal 30526 'Quick Clear' "$won"
# This team usually needs more than 45 seconds on Pokemon Stadium.
check_goal 18615 'Quick Clear' 'missed hearts 3 total 0'
# Optional Teamwork replaces each offer without moving the challenge fights.
check_goal 33811-curated-competitive-off-shuffle-teamwork 'Fast Friends' "$won"
check_goal 66990-curated-competitive-off-shuffle-teamwork 'Cover Me' "$won"
check_goal 31485-curated-competitive-off-shuffle-teamwork 'Double Guard' "$won"
doubles
