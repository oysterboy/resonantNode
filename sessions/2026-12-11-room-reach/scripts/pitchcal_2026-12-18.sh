#!/bin/bash
# Onset per pitch (decisions/2026-12-18-onset-per-pitch.md, firmware 14a4c3d4): calibrate every listener at 2000,
# 2500, 3000 and 3500 Hz the way cal2/cal3 did (B, 2 passes, RB level peak= logged), gather the four values per node
# into pitchcal_thr.json, then test the table halfway between points (2250, 2750 Hz: does the line hold?) on A and B.
cd "$(dirname "$0")/.."
PY=~/.platformio/penv/Scripts/python.exe
B="detection.scalar_max_duration_ms=550,detection.amp_medium=1200"
run() { $PY -u scripts/nightreach.py COM14 --skip R7 --reference "$1" --pitches "$1" --reasons "$1" "${@:2}" < /dev/null; }
echo "start $(date +%T)"
for p in 2000 2500 3000 3500; do
  run $p --passes 2 --reasons-m 20 --extra $B --out pcal_2026-12-18-$p
  $PY scripts/calthr.py pcal_2026-12-18-$p pcal_thr_$p.json 0.9
done
$PY - <<'PYEOF'
import json
out = {}
for p in (2000, 2500, 3000, 3500):
    for n, v in json.load(open("pcal_thr_%d.json" % p)).items():
        out.setdefault(n, {})["detection.scalar_onset_%d" % p] = v["detection.scalar_onset_threshold"]
json.dump(out, open("pitchcal_thr.json", "w"), indent=1)
print(json.dumps(out))
PYEOF
for p in 2750 2250; do
  run $p --passes 1 --extra-node pitchcal_thr.json --out ptest_2026-12-18-A$p
  run $p --passes 1 --extra-node pitchcal_thr.json --extra $B --out ptest_2026-12-18-B$p
done
echo "done $(date +%T)"
