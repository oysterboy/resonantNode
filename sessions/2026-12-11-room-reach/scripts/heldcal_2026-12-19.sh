#!/bin/bash
# Calibration on the held level (firmware 01d3e3f0, RB level held=): per call its own minimums, one pass per pitch,
# calthr --held into heldcal_<call>_thr.json, then each call tested with its own table at 2750 and 3000 Hz.
# S4flat = firefly's call (4 pulses, no swell, minimums 30 / 30); L = the stored call with the tryout minimums.
cd "$(dirname "$0")/.."
PY=~/.platformio/penv/Scripts/python.exe
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
FLAT="output.hop_trill_pulses=4,output.trill_swell_pulses=0,detection.scalar_min_duration_ms=30,detection.scalar_min_release_coverage_ms=30"
run() { $PY -u scripts/nightreach.py COM14 --skip R1,R7 --reference "$1" --pitches "$1" --reasons "$1" "${@:2}" < /dev/null; }
echo "start $(date +%T)"
for call in S4flat L; do
  X="$B"; [ $call = S4flat ] && X="$B,$FLAT"
  for p in 2500 2750 3000; do
    run $p --passes 1 --reasons-m 20 --extra "$X" --out hcal_2026-12-19-$call-$p
    $PY scripts/calthr.py hcal_2026-12-19-$call-$p hcal_thr_${call}_$p.json 0.9 --held --one-pass
  done
  $PY - $call <<'PYEOF'
import json, sys
c = sys.argv[1]; out = {}
for p in (2500, 2750, 3000):
    for n, v in json.load(open("hcal_thr_%s_%d.json" % (c, p))).items():
        out.setdefault(n, {})["detection.scalar_onset_%d" % p] = v["detection.scalar_onset_threshold"]
json.dump(out, open("heldcal_%s_thr.json" % c, "w"), indent=1)
print(c, json.dumps(out))
PYEOF
done
for call in S4flat L; do
  X="$B"; [ $call = S4flat ] && X="$B,$FLAT"
  for p in 2750 3000; do
    run $p --passes 1 --extra-node heldcal_${call}_thr.json --extra "$X" --out htest_2026-12-19-$call-$p
  done
done
echo "done $(date +%T)"
