#!/bin/bash
# Per-listener onset threshold (owner ok 2026-12-18) vs the shared one, at 3500 Hz. Thresholds from the calibration
# matrix cal_2026-12-18-B by scripts/calthr.py (cal_thr.json: midway between the quietest neighbour and the loudest
# 3+ call, at most 0.9 x the quietest neighbour). Second try: onset only, release stays 1500 (the first try raised
# release too, and the trill dips cut every call into 4-15 ms pieces: neighbours 22 %). Both B (550 ms, amp 1200).
cd "$(dirname "$0")/.."
PY=~/.platformio/penv/Scripts/python.exe
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
run() { $PY -u scripts/nightreach.py COM14 --skip R7,R12 --pitches 3500 --reference 3500 --passes 1 --reasons 3500 --extra $B "$@" < /dev/null; }
echo "start $(date +%T)"
for i in 1 2; do
  run --out thr2_2026-12-18-B$i
  run --out thr2_2026-12-18-T$i --extra-node cal_thr_onset.json
done
echo "done $(date +%T)"
