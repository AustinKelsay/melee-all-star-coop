#!/bin/sh
set -eu

demo=./build/rehearse
expect() {
    output=$("$demo" "$@")
    actual=$(printf '%s\n' "$output" | tail -n 1)
    [ "$actual" = "$ending" ] || { echo "$output"; exit 1; }
}
ending=Victory
expect
echo "$output" | grep -Fq 'Encounter 2 | A 37% | B 0% | Hearts 0'
expect out 81 save 64 out
echo "$output" | grep -Fq 'Encounter 2 | A 100% | B 81% | Hearts 1'
ending=Defeat
expect out out
expect 0 12 heal-a out out
for bad in '5 6' 'out out save 5 6' '5 6 garbage 4 5' '5 6 save 4 -1' '4x 7 save 4 5'; do
    if "$demo" $bad >/dev/null 2>&1; then echo "Accepted $bad"; exit 1; fi
done
plans=$("$demo" --challenges 13-normal-33811)
echo "$plans" | grep -Fq 'Fight 1 | Dream Land | Stand Together | Both players must survive'
echo "$plans" | grep -Fq 'Fight 5 |'
[ "$(echo "$plans" | grep -c '^Fight ')" = 4 ]
lineup=$("$demo" --route 7-easy-33811-competitive-vanilla-classic)
echo "$lineup" | grep -Fq 'Stages Competitive | AI Vanilla | Items Classic'
echo "$lineup" | grep -Fq 'Fight 7 | Final Destination | CPU level 6'
[ "$(echo "$lineup" | grep -c '^Fight ')" = 7 ]
[ "$(echo "$lineup" | grep -c 'Final Destination')" = 2 ]
encore=$("$demo" --route 7-easy-33811-curated-competitive-off-themed-teamwork-encore)
echo "$encore" | grep -Fq 'Lineup Themed | Goals Teamwork | Finale Encore'
echo "$encore" | grep -Fq 'Fast Friends | Win within 60s with both alive'
echo "$encore" | grep -Fq 'Fight 3 | Battlefield | CPU level 3 | Themed duo Balloon Club'
echo "$encore" | grep -Fq 'Fight 7 | Final Destination | CPU level 6 | Encore | Peach has 2 stocks'
[ "$(echo "$encore" | grep -c '2 stocks')" = 1 ]
echo "Rehearsal tests passed"
