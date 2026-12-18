#!/bin/bash
# The 3500 Hz thresholds (cal2_thr_onset.json) let only 38 % of neighbours through at 3000 Hz (thr3_): calibrate at
# 3000 the same way as cal2 (B, 2 passes, every listener logging RB level peak=), then test A and B with the result.
cd "$(dirname "$0")/.."
PY=~/.platformio/penv/Scripts/python.exe
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
run() { $PY -u scripts/nightreach.py COM14 --skip R7 --pitches 3000 --reference 3000 --reasons 3000 "$@" < /dev/null; }
echo "start $(date +%T)"
run --passes 2 --reasons-m 20 --extra $B --out cal3_2026-12-18-B3000
$PY scripts/calthr.py cal3_2026-12-18-B3000 cal3_thr.json 0.9
$PY -c "
import json;d=json.load(open('cal3_thr.json'))
json.dump({n:{'detection.scalar_onset_threshold':v['detection.scalar_onset_threshold']} for n,v in d.items()},open('cal3_thr_onset.json','w'),indent=1)"
run --passes 1 --extra-node cal3_thr_onset.json --out thr4_2026-12-18-A3000
run --passes 1 --extra-node cal3_thr_onset.json --extra $B --out thr4_2026-12-18-B3000
echo "done $(date +%T)"
