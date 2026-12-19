#!/bin/bash
# S4flat with shorter duration minimums, the onsets unchanged (seven-point table, preset B): does the short call come
# back by the time checks alone? One knob per round: min duration 70 -> 30, then also min release coverage 60 -> 30.
# 2750 Hz, one pass each, live params only (nightreach ends with PARAM LOAD and mute).
cd "$(dirname "$0")/.."
PY=~/.platformio/penv/Scripts/python.exe
RR=../2026-12-11-room-reach
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
FLAT="output.hop_trill_pulses=4,output.trill_swell_pulses=0"
run() { $PY -u $RR/scripts/nightreach.py COM14 --skip R1,R7 --reference 2750 --pitches 2750 --reasons 2750 \
          --passes 1 --extra-node $RR/pitchcal7_thr.json "$@" < /dev/null; }
echo "start $(date +%T)"
run --extra "$B,$FLAT,detection.scalar_min_duration_ms=30" --out shortdur_2026-12-19-d30
run --extra "$B,$FLAT,detection.scalar_min_duration_ms=30,detection.scalar_min_release_coverage_ms=30" --out shortdur_2026-12-19-d30c30
echo "done $(date +%T)"
