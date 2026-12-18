#!/bin/bash
# Per-listener onset (cal2_thr_onset.json, calibrated at 3500 Hz without R1, R7 left out) before storing it
# (owner ok 2026-12-18): does it hold at 3000 Hz, the top of the stored pitch range, and on the stored A preset
# (max 450, amp 1500) as well as on B (550, 1200)? B at 3500 with the thresholds was tested in thr2.
cd "$(dirname "$0")/.."
PY=~/.platformio/penv/Scripts/python.exe
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
run() { $PY -u scripts/nightreach.py COM14 --skip R7 --passes 1 --extra-node cal2_thr_onset.json "$@" < /dev/null; }
echo "start $(date +%T)"
for i in 1 2; do
  run --pitches 3000 --reference 3000 --reasons 3000 --extra $B --out thr3_2026-12-18-B3000-$i
  run --pitches 3000 --reference 3000 --reasons 3000 --out thr3_2026-12-18-A3000-$i
  run --pitches 3500 --reference 3500 --reasons 3500 --out thr3_2026-12-18-A3500-$i
done
echo "done $(date +%T)"
