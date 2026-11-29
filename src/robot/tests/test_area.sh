#!/bin/sh
# Dry-run contract of zigma-area: 4*N corners per axis, unchanged single-area JSON.
set -eu
bin=$1
one=$("$bin" --dry-run -10 -20 30 40)
[ "$one" = '{"ProtocolVersion":"1.0","WorkStatus":"PlanningRect","planning_rect_x":[-10,-10,30,30],"planning_rect_y":[-20,40,40,-20],"cmd_origin":"app"}' ]
two=$("$bin" --dry-run -10 -20 30 40 50 60 70 80)
[ "$two" = '{"ProtocolVersion":"1.0","WorkStatus":"PlanningRect","planning_rect_x":[-10,-10,30,30,50,50,70,70],"planning_rect_y":[-20,40,40,-20,60,80,80,60],"cmd_origin":"app"}' ]
ten=$(seq 0 9 | while read i; do printf '%s ' $i $i $((i+5)) $((i+5)); done)
# shellcheck disable=SC2086
"$bin" --dry-run $ten | grep -q '"planning_rect_x":\[0,0,5,5,1,1,6,6,'
eleven=$(seq 0 10 | while read i; do printf '%s ' $i $i $((i+5)) $((i+5)); done)
# shellcheck disable=SC2086
if "$bin" --dry-run $eleven >/dev/null 2>&1; then echo "11 rectangles accepted" >&2; exit 1; fi
for bad in "1 2 3" "5 5 1 9" "0 0 4 4 9 9 9 12" "0 0 4 x" "0 0 4 20001"; do
 # shellcheck disable=SC2086
 if "$bin" --dry-run $bad >/dev/null 2>&1; then echo "accepted: $bad" >&2; exit 1; fi
done
echo 'zigma-area 1..10 rectangles, limits and invalid input: PASS'
