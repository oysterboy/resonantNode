#!/bin/bash
# Max duration 550 (B) vs 660 (C) on the 784 ms history image 5ec485b4 (owner ok 2026-12-18: "800 ms bauen und
# testen"). One variable: both with amp 1200. Quiet listen with C first (does the longer gate let room noise in?),
# then B-C-B-C at 3000 and 3500 Hz, reasons logged at 3500. R7 and R12 left out, R1 stays on jingle.
cd "$(dirname "$0")/.."
# C is 660, not 670: with the presets' 20 ms debounce the 784 ms history holds 664 (RB plan_check).
PY=~/.platformio/penv/Scripts/python.exe
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
C="detection.scalar_max_duration_ms=660,detection.amp_medium=1200"
P=3000,3500
run() { $PY -u scripts/nightreach.py COM14 --skip R7,R12 "$@" < /dev/null; }
echo "start $(date +%T)"
run --out maxdur_2026-12-18-quiet-C --pitches $P --reference 3000 --passes 1 --listen 150 --extra $C
for i in 1 2; do
  run --out maxdur_2026-12-18-B$i --pitches $P --reference 3000 --passes 1 --reasons 3500 --extra $B
  run --out maxdur_2026-12-18-C$i --pitches $P --reference 3000 --passes 1 --reasons 3500 --extra $C
done
echo "done $(date +%T)"
