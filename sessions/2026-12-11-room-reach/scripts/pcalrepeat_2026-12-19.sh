#!/bin/bash
# Second calibration of the three new points, to compare with the first (calrepeat.py). Starts after pitchcal7.
cd "$(dirname "$0")/.."
PY=~/.platformio/penv/Scripts/python.exe
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
until grep -q "^done" pitchcal7_2026-12-18.log; do sleep 30; done
echo "start $(date +%T)"
for p in 2250 2750 3250; do
  $PY -u scripts/nightreach.py COM14 --skip R7 --reference $p --pitches $p --reasons $p --passes 2 --reasons-m 20 --extra $B --out pcalR_2026-12-19-$p < /dev/null
  $PY scripts/calrepeat.py pcal_2026-12-18-$p pcalR_2026-12-19-$p
done
echo "done $(date +%T)"
