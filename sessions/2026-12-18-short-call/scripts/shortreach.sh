#!/bin/bash
# The short call's reach (docs/research/firefly-sync.md on main, "Bench check plan", part 1): who hears whom with
# the stored grain15 call (L, ~375 ms) against a 4-pulse version of it (S4, ~165 ms) and the same without the swell
# (S4flat), interleaved per pitch so the room and the day are the same for all three. Firmware: the image the boards
# run (6f4775c7; nightreach.py checks the build by NET PING). Live params only: every nightreach run ends with
# PARAM LOAD and mute on every node. Onset per listener from the room-reach calibration (pitchcal_thr.json), preset
# B's two values as in the ptest runs. About 25-30 minutes.
#
#   bash scripts/shortreach.sh [COM14]
cd "$(dirname "$0")/.."
PY=~/.platformio/penv/Scripts/python.exe
PORT=${1:-COM14}
RR=../2026-12-11-room-reach
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
S4="output.hop_trill_pulses=4"
FLAT="output.hop_trill_pulses=4,output.trill_swell_pulses=0"
D=$(date +%F)
run() { $PY -u $RR/scripts/nightreach.py "$PORT" --skip R1,R7 --reference "$1" --pitches "$1" --reasons "$1" \
          --passes 1 --extra-node $RR/${THR:-pitchcal_thr.json} "${@:2}" < /dev/null; }
echo "start $(date +%T)"
for p in 2750 3000; do
  run $p --extra "$B" --out short_$D-L-$p
  run $p --extra "$B,$S4" --out short_$D-S4-$p
  run $p --extra "$B,$FLAT" --out short_$D-S4flat-$p
done
echo "done $(date +%T)"
# Into the model (main checkout): python tools/sim/firefly.py --matrix bench/sessions/2026-12-18-short-call/
#   short_<date>-S4-2750/matrices.jsonl --train-ms 165 [--excited 3 --rest-ms 15000 --lock-ms 400]
