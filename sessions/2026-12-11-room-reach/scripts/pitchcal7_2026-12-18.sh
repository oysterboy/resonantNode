#!/bin/bash
# Onset per pitch at seven points (firmware 8cba7e7a): calibrate 2250, 2750 and 3250 Hz the way pitchcal did (B,
# 2 passes), join them with the same evening's 2000/2500/3000/3500 values into pitchcal7_thr.json, then test B at
# 2250 and 2750 Hz (the midpoints that lost neighbours with four points) and at 2625 Hz (between two bins).
cd "$(dirname "$0")/.."
PY=~/.platformio/penv/Scripts/python.exe
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
run() { $PY -u scripts/nightreach.py COM14 --skip R7 --reference "$1" --pitches "$1" --reasons "$1" "${@:2}" < /dev/null; }
echo "start $(date +%T)"
for p in 2250 2750 3250; do
  run $p --passes 2 --reasons-m 20 --extra $B --out pcal_2026-12-18-$p
  $PY scripts/calthr.py pcal_2026-12-18-$p pcal_thr_$p.json 0.9
done
$PY - <<'PYEOF'
import json
out = {}
for p in range(2000, 3501, 250):
    for n, v in json.load(open("pcal_thr_%d.json" % p)).items():
        out.setdefault(n, {})["detection.scalar_onset_%d" % p] = v["detection.scalar_onset_threshold"]
json.dump(out, open("pitchcal7_thr.json", "w"), indent=1)
print(json.dumps(out))
PYEOF
for p in 2750 2250 2625; do
  run $p --passes 1 --extra-node pitchcal7_thr.json --extra $B --out ptest7_2026-12-18-B$p
done
echo "done $(date +%T)"
